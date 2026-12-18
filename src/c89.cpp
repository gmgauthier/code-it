/* SPDX-License-Identifier: Unlicense */

#include "c89.hpp"

#include <map>
#include <utility>

namespace codeit {
namespace {

constexpr const char* kNotC89 = "That is not C89.";
constexpr const char* kSlash = "// is not C89.";
constexpr const char* kPointer = "A pointer does not fit in an int.";
constexpr const char* kStruct = "That struct's size differs.";
constexpr const char* k8086 = "That needs the 8086.";
constexpr const char* kAmiga = "That needs the Amiga.";
constexpr const char* kHighByte = "That uses the high byte of a pointer.";

enum class Base { None, Void, Char, Short, Int, Long, Struct, Float };

struct AbsType {
  Base base = Base::None;
  int pointers = 0;
  bool is_array = false;
  bool array_unknown = false;
  int array_len = 0;
  std::string tag;
  bool known = false;
};

struct Param {
  std::string name;
  AbsType type;
};

struct Declarator {
  std::string name;
  AbsType type;
  bool function = false;
  std::vector<Param> params;
  int line = 1;
};

struct Span {
  int size = -1;
  int align = 1;
};

bool word_start(char c)
{
  const auto u = static_cast<unsigned char>(c);
  return (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || u == '_';
}

bool word_char(char c)
{
  const auto u = static_cast<unsigned char>(c);
  return word_start(c) || (u >= '0' && u <= '9');
}

Span scalar_span(CModel model, Base base)
{
  if (base == Base::Char) {
    if (model == CModel::AtariSt)
      return {1, 2};
    return {1, 1};
  }
  if (base == Base::Short)
    return {2, 2};
  if (base == Base::Int) {
    if (model == CModel::Amiga || model == CModel::Macintosh || model == CModel::Gst)
      return {4, 4};
    return {2, 2};
  }
  if (base == Base::Long) {
    if (model == CModel::Amiga || model == CModel::Macintosh || model == CModel::Gst)
      return {4, 4};
    return {4, 2};
  }
  return {-1, 1};
}

/* Amiga SAS/C, the Macintosh model, and the GST row use a 32-bit pointer
   on a longword. The default ST row keeps that pointer on a word. */
Span pointer_span(CModel model)
{
  if (model == CModel::Intel8086)
    return {2, 2};
  if (model == CModel::AtariSt)
    return {4, 2};
  return {4, 4};
}

bool space_byte(char c)
{
  return c == ' ' || c == '\t' || c == '\r';
}

bool match_word(const std::string& text, std::size_t& begin, std::size_t end, const char* word)
{
  for (std::size_t k = 0; word[k] != '\0'; ++k) {
    if (begin >= end || text[begin] != word[k])
      return false;
    ++begin;
  }
  return true;
}

/* The line, aside from leading and trailing whitespace, is `#pragma gst`. */
bool gst_directive(const std::string& text, std::size_t begin, std::size_t end)
{
  while (begin < end && space_byte(text[begin]))
    ++begin;
  if (begin >= end || text[begin] != '#')
    return false;
  ++begin;
  while (begin < end && space_byte(text[begin]))
    ++begin;
  if (!match_word(text, begin, end, "pragma"))
    return false;
  if (begin >= end || !space_byte(text[begin]))
    return false;
  while (begin < end && space_byte(text[begin]))
    ++begin;
  if (!match_word(text, begin, end, "gst"))
    return false;
  while (begin < end && space_byte(text[begin]))
    ++begin;
  return begin == end;
}

bool file_has_gst(const std::string& text)
{
  std::size_t begin = 0;
  for (std::size_t i = 0; i <= text.size(); ++i) {
    if (i == text.size() || text[i] == '\n') {
      if (gst_directive(text, begin, i))
        return true;
      begin = i + 1;
    }
  }
  return false;
}

int align_up(int offset, int align)
{
  if (align < 1)
    align = 1;
  return (offset + align - 1) & ~(align - 1);
}

struct StructDef {
  std::vector<AbsType> fields;
  bool known = false;
};

using Structs = std::map<std::string, StructDef>;

Span measure(CModel model, const AbsType& type, const Structs& structs, int depth);

Span layout(CModel model, const std::vector<AbsType>& fields, const Structs& structs, int depth)
{
  int end = 0;
  int max_align = 1;
  for (const auto& field : fields) {
    const Span span = measure(model, field, structs, depth + 1);
    if (span.size < 0)
      return {-1, 1};
    const int align = span.align < 1 ? 1 : span.align;
    end = align_up(end, align);
    end += span.size;
    if (align > max_align)
      max_align = align;
  }
  if (end == 0)
    return {0, 1};
  return {align_up(end, max_align), max_align};
}

Span measure(CModel model, const AbsType& type, const Structs& structs, int depth)
{
  if (depth > 16 || !type.known || type.array_unknown)
    return {-1, 1};
  Span elem{-1, 1};
  if (type.pointers > 0) {
    elem = pointer_span(model);
  } else if (type.base == Base::Struct) {
    const auto found = structs.find(type.tag);
    if (found == structs.end() || !found->second.known)
      return {-1, 1};
    elem = layout(model, found->second.fields, structs, depth + 1);
  } else {
    elem = scalar_span(model, type.base);
  }
  if (elem.size < 0)
    return {-1, 1};
  if (type.is_array) {
    if (type.array_len < 1)
      return {-1, 1};
    elem.size *= type.array_len;
  }
  return elem;
}

class Parser {
 public:
  Parser(const std::string& text, CModel model)
      : text_(text),
        model_(model),
        gst_(file_has_gst(text))
  {
    scopes_.emplace_back();
  }

  C89Report run()
  {
    while (!done()) {
      skip_space();
      if (done())
        break;
      if (at_line_start_ && peek_char('#')) {
        std::size_t end = i_;
        while (end < text_.size() && text_[end] != '\n')
          ++end;
        if (gst_directive(text_, i_, end))
          gst_ = true;
        skip_preproc();
        continue;
      }
      if (starts_decl())
        parse_declaration(true);
      else
        bump();
    }
    C89Report report;
    report.notes = std::move(notes_);
    report.structs = std::move(structs_out_);
    return report;
  }

 private:
  const std::string& text_;
  CModel model_;
  bool gst_ = false;
  std::size_t i_ = 0;
  int line_ = 1;
  bool at_line_start_ = true;
  std::vector<C89Note> notes_;
  std::vector<std::map<std::string, AbsType>> scopes_;
  Structs structs_;
  std::vector<C89Struct> structs_out_;

  bool done() const
  {
    return i_ >= text_.size();
  }

  char cur() const
  {
    return done() ? '\0' : text_[i_];
  }

  void bump()
  {
    if (done())
      return;
    if (text_[i_] == '\n') {
      ++line_;
      at_line_start_ = true;
    } else if (text_[i_] != ' ' && text_[i_] != '\t' && text_[i_] != '\r' && text_[i_] != '\f' &&
               text_[i_] != '\v') {
      at_line_start_ = false;
    }
    ++i_;
  }

  void skip_block_comment()
  {
    i_ += 2;
    at_line_start_ = false;
    while (!done()) {
      if (text_[i_] == '\n') {
        ++line_;
        ++i_;
        continue;
      }
      if (text_[i_] == '*' && i_ + 1 < text_.size() && text_[i_ + 1] == '/') {
        i_ += 2;
        return;
      }
      ++i_;
    }
  }

  void skip_line_comment()
  {
    add_note(line_, kSlash);
    i_ += 2;
    while (!done() && text_[i_] != '\n')
      ++i_;
  }

  void skip_space()
  {
    while (!done()) {
      const char c = text_[i_];
      if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') {
        ++i_;
        continue;
      }
      if (c == '\n') {
        ++line_;
        ++i_;
        at_line_start_ = true;
        continue;
      }
      if (c == '/' && i_ + 1 < text_.size() && text_[i_ + 1] == '*') {
        skip_block_comment();
        continue;
      }
      if (c == '/' && i_ + 1 < text_.size() && text_[i_ + 1] == '/') {
        skip_line_comment();
        continue;
      }
      break;
    }
  }

  void skip_string()
  {
    const char quote = cur();
    bump();
    while (!done() && cur() != quote) {
      if (cur() == '\\') {
        bump();
        if (!done())
          bump();
        continue;
      }
      bump();
    }
    if (!done())
      bump();
  }

  void skip_preproc()
  {
    while (!done()) {
      if (text_[i_] == '\\' && i_ + 1 < text_.size() && text_[i_ + 1] == '\n') {
        i_ += 2;
        ++line_;
        continue;
      }
      if (text_[i_] == '\n') {
        ++i_;
        ++line_;
        at_line_start_ = true;
        return;
      }
      ++i_;
    }
  }

  bool peek_char(char c)
  {
    skip_space();
    return cur() == c;
  }

  bool eat(char c)
  {
    if (!peek_char(c))
      return false;
    bump();
    return true;
  }

  std::string read_word()
  {
    skip_space();
    if (!word_start(cur()))
      return {};
    const std::size_t start = i_;
    bump();
    while (!done() && word_char(cur()))
      bump();
    return text_.substr(start, i_ - start);
  }

  bool word_is(const char* want)
  {
    skip_space();
    if (!word_start(cur()))
      return false;
    std::size_t n = 0;
    while (want[n] != '\0')
      ++n;
    if (i_ + n > text_.size() || text_.compare(i_, n, want) != 0)
      return false;
    if (i_ + n < text_.size() && word_char(text_[i_ + n]))
      return false;
    return true;
  }

  bool take_word(const char* want)
  {
    if (!word_is(want))
      return false;
    read_word();
    return true;
  }

  void add_note(int line, const char* message)
  {
    for (const auto& note : notes_) {
      if (note.line == line && note.message == message)
        return;
    }
    notes_.push_back(C89Note{line, message});
  }

  void extension(const std::string& word, int line)
  {
    if (word == "far" || word == "near" || word == "huge") {
      if (model_ != CModel::Intel8086)
        add_note(line, k8086);
      return;
    }
    if (word == "__chip" || word == "__saveds") {
      if (model_ != CModel::Amiga)
        add_note(line, kAmiga);
    }
  }

  bool is_extension(const std::string& word) const
  {
    return word == "far" || word == "near" || word == "huge" || word == "__chip" ||
           word == "__saveds";
  }

  bool is_spec_word(const std::string& word) const
  {
    return word == "void" || word == "char" || word == "short" || word == "int" || word == "long" ||
           word == "signed" || word == "unsigned" || word == "float" || word == "double" ||
           word == "struct" || word == "enum" || word == "const" || word == "volatile" ||
           word == "static" || word == "extern" || word == "register" || word == "auto" ||
           word == "typedef" || is_extension(word);
  }

  bool starts_decl()
  {
    skip_space();
    if (!word_start(cur()))
      return false;
    const std::size_t save_i = i_;
    const int save_line = line_;
    const bool save_bol = at_line_start_;
    const std::string word = read_word();
    i_ = save_i;
    line_ = save_line;
    at_line_start_ = save_bol;
    return is_spec_word(word);
  }

  void skip_balanced(char open, char close)
  {
    if (!eat(open))
      return;
    int depth = 1;
    while (!done() && depth > 0) {
      skip_space();
      if (done())
        return;
      if (cur() == '"' || cur() == '\'') {
        skip_string();
        continue;
      }
      if (cur() == open) {
        ++depth;
        bump();
        continue;
      }
      if (cur() == close) {
        --depth;
        bump();
        continue;
      }
      bump();
    }
  }

  void skip_rest(bool comma_stops)
  {
    int paren = 0;
    while (!done()) {
      skip_space();
      if (done())
        return;
      if (cur() == '"' || cur() == '\'') {
        skip_string();
        continue;
      }
      if (cur() == '(') {
        ++paren;
        bump();
        continue;
      }
      if (cur() == ')') {
        if (paren > 0)
          --paren;
        bump();
        continue;
      }
      if (paren == 0 && comma_stops && cur() == ',')
        return;
      if (paren == 0 && (cur() == ';' || cur() == '{' || cur() == '}')) {
        if (cur() == ';')
          bump();
        return;
      }
      bump();
    }
  }

  int parse_array_len()
  {
    skip_space();
    if (cur() < '0' || cur() > '9')
      return -1;
    int value = 0;
    while (!done() && cur() >= '0' && cur() <= '9') {
      value = value * 10 + (cur() - '0');
      bump();
    }
    return value;
  }

  AbsType parse_enum()
  {
    skip_space();
    if (word_start(cur()))
      read_word();
    if (peek_char('{'))
      skip_balanced('{', '}');
    AbsType type;
    type.base = Base::Int;
    type.known = true;
    return type;
  }

  void finish_struct(const std::string& name, const std::vector<AbsType>& fields, bool known,
                     int line)
  {
    if (!name.empty())
      structs_[name] = StructDef{fields, known};
    if (!known)
      return;
    const CModel st_model = gst_ && model_ == CModel::AtariSt ? CModel::Gst : CModel::AtariSt;
    const int s86 = layout(CModel::Intel8086, fields, structs_, 0).size;
    const int sst = layout(st_model, fields, structs_, 0).size;
    const int sam = layout(CModel::Amiga, fields, structs_, 0).size;
    const int smac = layout(CModel::Macintosh, fields, structs_, 0).size;
    if (s86 < 0 || sst < 0 || sam < 0 || smac < 0) {
      if (!name.empty())
        structs_[name].known = false;
      return;
    }
    if (!name.empty())
      structs_out_.push_back(C89Struct{name, C89Size{s86, sst, sam, smac}});
    if (s86 != sst || sst != sam || sam != smac)
      add_note(line, kStruct);
  }

  AbsType parse_struct()
  {
    const int line = line_;
    std::string name;
    skip_space();
    if (word_start(cur()))
      name = read_word();
    AbsType type;
    type.base = Base::Struct;
    type.tag = name;
    if (!peek_char('{')) {
      const auto found = structs_.find(name);
      type.known = found != structs_.end() && found->second.known;
      return type;
    }
    eat('{');
    std::vector<AbsType> fields;
    bool known = true;
    while (!done() && !peek_char('}')) {
      if (!starts_decl()) {
        known = false;
        bump();
        continue;
      }
      const AbsType spec = parse_specs();
      if (!eat('}')) {
        do {
          Declarator decl = parse_declarator(spec, false);
          if (eat(':')) {
            known = false;
            parse_array_len();
          } else if (decl.function || !decl.type.known) {
            known = false;
          } else {
            fields.push_back(decl.type);
          }
        } while (eat(','));
        eat(';');
      }
    }
    eat('}');
    finish_struct(name, fields, known, line);
    type.known = known;
    return type;
  }

  AbsType parse_specs()
  {
    AbsType type;
    bool saw_long = false;
    bool saw_short = false;
    bool saw_char = false;
    bool saw_int = false;
    bool saw_signed = false;
    bool saw_void = false;
    bool saw_float = false;
    bool saw_struct = false;
    int long_count = 0;
    while (!done()) {
      skip_space();
      if (!word_start(cur()))
        break;
      const std::size_t save = i_;
      const int save_line = line_;
      const bool save_bol = at_line_start_;
      const int word_line = line_;
      const std::string word = read_word();
      if (!is_spec_word(word)) {
        i_ = save;
        line_ = save_line;
        at_line_start_ = save_bol;
        break;
      }
      if (is_extension(word)) {
        extension(word, word_line);
        continue;
      }
      if (word == "const" || word == "volatile" || word == "static" || word == "extern" ||
          word == "register" || word == "auto" || word == "typedef")
        continue;
      if (word == "struct") {
        type = parse_struct();
        saw_struct = true;
        continue;
      }
      if (word == "enum") {
        type = parse_enum();
        saw_struct = true;
        continue;
      }
      if (word == "long") {
        ++long_count;
        saw_long = true;
      } else if (word == "short") {
        saw_short = true;
      } else if (word == "char") {
        saw_char = true;
      } else if (word == "int") {
        saw_int = true;
      } else if (word == "signed" || word == "unsigned") {
        saw_signed = true;
      } else if (word == "void") {
        saw_void = true;
      } else if (word == "float" || word == "double") {
        saw_float = true;
      }
    }
    if (long_count > 1)
      add_note(line_, kNotC89);
    if (saw_struct)
      return type;
    if (saw_float) {
      type.base = Base::Float;
      type.known = false;
      return type;
    }
    if (saw_void)
      type.base = Base::Void;
    else if (saw_char)
      type.base = Base::Char;
    else if (saw_short)
      type.base = Base::Short;
    else if (saw_long)
      type.base = Base::Long;
    else if (saw_int || saw_signed)
      type.base = Base::Int;
    type.known = type.base == Base::Char || type.base == Base::Short || type.base == Base::Int ||
                 type.base == Base::Long;
    return type;
  }

  bool param_list_ahead()
  {
    skip_space();
    if (cur() == ')')
      return true;
    if (!word_start(cur()))
      return false;
    const std::size_t save = i_;
    const int save_line = line_;
    const bool save_bol = at_line_start_;
    const std::string word = read_word();
    i_ = save;
    line_ = save_line;
    at_line_start_ = save_bol;
    return is_spec_word(word);
  }

  std::vector<Param> parse_params()
  {
    std::vector<Param> params;
    eat('(');
    skip_space();
    if (eat(')'))
      return params;
    if (word_is("void")) {
      const std::size_t save = i_;
      const int save_line = line_;
      const bool save_bol = at_line_start_;
      read_word();
      if (peek_char(')')) {
        eat(')');
        return params;
      }
      i_ = save;
      line_ = save_line;
      at_line_start_ = save_bol;
    }
    while (!done() && !peek_char(')')) {
      const AbsType spec = parse_specs();
      Declarator decl = parse_declarator(spec, false);
      if (!decl.name.empty())
        params.push_back(Param{decl.name, decl.type});
      if (!eat(','))
        break;
    }
    eat(')');
    return params;
  }

  Declarator parse_declarator(const AbsType& base, bool keep_params)
  {
    Declarator decl;
    decl.type = base;
    decl.line = line_;
    int stars = 0;
    while (!done()) {
      skip_space();
      if (eat('*')) {
        ++stars;
        continue;
      }
      if (!word_start(cur()))
        break;
      const std::size_t save = i_;
      const int save_line = line_;
      const bool save_bol = at_line_start_;
      const int word_line = line_;
      const std::string word = read_word();
      if (!is_extension(word) && word != "const" && word != "volatile") {
        i_ = save;
        line_ = save_line;
        at_line_start_ = save_bol;
        break;
      }
      if (is_extension(word))
        extension(word, word_line);
    }
    if (peek_char('(') && !param_list_ahead()) {
      eat('(');
      Declarator inner = parse_declarator(base, false);
      eat(')');
      while (eat('[')) {
        inner.type.is_array = true;
        const int len = parse_array_len();
        if (len < 0)
          inner.type.array_unknown = true;
        else
          inner.type.array_len = inner.type.array_len == 0 ? len : inner.type.array_len * len;
        eat(']');
      }
      if (peek_char('('))
        inner.function = true;
      if (keep_params && peek_char('('))
        inner.params = parse_params();
      else if (peek_char('('))
        parse_params();
      inner.type.pointers += stars;
      if (inner.type.pointers > 0)
        inner.type.known = true;
      return inner;
    }
    if (word_start(cur())) {
      decl.line = line_;
      decl.name = read_word();
    }
    decl.type.pointers += stars;
    if (decl.type.pointers > 0)
      decl.type.known = true;
    while (eat('[')) {
      decl.type.is_array = true;
      const int len = parse_array_len();
      if (len < 0)
        decl.type.array_unknown = true;
      else
        decl.type.array_len = decl.type.array_len == 0 ? len : decl.type.array_len * len;
      eat(']');
    }
    if (peek_char('(') && (param_list_ahead() || peek_char('('))) {
      decl.function = true;
      if (keep_params)
        decl.params = parse_params();
      else
        parse_params();
    }
    return decl;
  }

  void bind(const std::string& name, const AbsType& type)
  {
    if (name.empty() || scopes_.empty())
      return;
    scopes_.back()[name] = type;
  }

  AbsType lookup(const std::string& name) const
  {
    for (auto scope = scopes_.rbegin(); scope != scopes_.rend(); ++scope) {
      const auto found = scope->find(name);
      if (found != scope->end())
        return found->second;
    }
    return {};
  }

  bool is_int(const AbsType& type) const
  {
    return type.known && type.base == Base::Int && type.pointers == 0 && !type.is_array;
  }

  bool is_pointer_value(const AbsType& type) const
  {
    return type.known && (type.pointers > 0 || type.is_array);
  }

  bool rhs_is_pointer()
  {
    bool addr = false;
    int deref = 0;
    while (!done()) {
      skip_space();
      if (eat('&')) {
        addr = true;
        deref = 0;
        continue;
      }
      if (eat('*')) {
        if (!addr)
          ++deref;
        continue;
      }
      if (eat('+') || eat('-') || eat('!') || eat('~'))
        continue;
      if (!peek_char('(') || !param_list_ahead())
        break;
      eat('(');
      const AbsType cast = parse_specs();
      Declarator decl = parse_declarator(cast, false);
      eat(')');
      if (is_pointer_value(decl.type))
        addr = true;
      (void)decl;
    }
    skip_space();
    if (!word_start(cur()))
      return false;
    const std::string name = read_word();
    if (peek_char('('))
      return false;
    const AbsType type = lookup(name);
    if (!type.known && !addr)
      return false;
    int level = type.pointers;
    if (type.is_array)
      ++level;
    if (addr)
      ++level;
    level -= deref;
    return level > 0;
  }

  int hex_digit(char c) const
  {
    if (c >= '0' && c <= '9')
      return c - '0';
    if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
      return c - 'A' + 10;
    return -1;
  }

  /* Bits 24 through 31 are the high byte of a 32-bit pointer. A 68000
     Macintosh address uses 24 bits, so a program can hide a flag there. */
  bool take_high_constant(bool& high)
  {
    skip_space();
    if (cur() < '0' || cur() > '9')
      return false;
    unsigned long value = 0;
    const bool hex = cur() == '0' && i_ + 2 < text_.size() &&
                     (text_[i_ + 1] == 'x' || text_[i_ + 1] == 'X') &&
                     hex_digit(text_[i_ + 2]) >= 0;
    if (hex) {
      bump();
      bump();
      int digit = hex_digit(cur());
      while (digit >= 0) {
        value = value * 16UL + static_cast<unsigned long>(digit);
        bump();
        digit = hex_digit(cur());
      }
    } else {
      while (!done() && cur() >= '0' && cur() <= '9') {
        value = value * 10UL + static_cast<unsigned long>(cur() - '0');
        bump();
      }
    }
    while (!done() && (cur() == 'u' || cur() == 'U' || cur() == 'l' || cur() == 'L'))
      bump();
    high = (value & 0xFF000000UL) != 0;
    return true;
  }

  void note_high_byte(int line, bool comma_stops, bool saw_or)
  {
    bool saw_high = false;
    int paren = 0;
    while (!done()) {
      skip_space();
      if (done())
        break;
      if (cur() == '"' || cur() == '\'') {
        skip_string();
        continue;
      }
      if (cur() == '(') {
        ++paren;
        bump();
        continue;
      }
      if (cur() == ')') {
        if (paren > 0)
          --paren;
        bump();
        continue;
      }
      if (paren == 0 && comma_stops && cur() == ',')
        break;
      if (paren == 0 && (cur() == ';' || cur() == '{' || cur() == '}')) {
        if (cur() == ';')
          bump();
        break;
      }
      if (cur() == '|' && i_ + 1 < text_.size() && text_[i_ + 1] == '|') {
        bump();
        bump();
        continue;
      }
      if (cur() == '|') {
        saw_or = true;
        bump();
        continue;
      }
      bool high = false;
      if (take_high_constant(high)) {
        if (high)
          saw_high = true;
        continue;
      }
      bump();
    }
    if (saw_or && saw_high)
      add_note(line, kHighByte);
  }

  void check_store(const AbsType& dest, int line, bool comma_stops)
  {
    if (is_int(dest) && rhs_is_pointer())
      add_note(line, kPointer);
    if (model_ == CModel::Macintosh && is_pointer_value(dest))
      note_high_byte(line, comma_stops, false);
    else
      skip_rest(comma_stops);
  }

  void parse_block(const std::vector<Param>& params)
  {
    eat('{');
    scopes_.emplace_back();
    for (const auto& param : params)
      bind(param.name, param.type);
    while (!done() && !peek_char('}')) {
      if (starts_decl())
        parse_declaration(true);
      else
        parse_statement();
    }
    eat('}');
    if (!scopes_.empty())
      scopes_.pop_back();
  }

  void parse_statement()
  {
    skip_space();
    if (done() || peek_char('}'))
      return;
    if (eat('{')) {
      /* The brace was consumed. Parse the rest as a block body. */
      scopes_.emplace_back();
      while (!done() && !peek_char('}')) {
        if (starts_decl())
          parse_declaration(true);
        else
          parse_statement();
      }
      eat('}');
      if (!scopes_.empty())
        scopes_.pop_back();
      return;
    }
    if (take_word("if") || take_word("while") || take_word("switch")) {
      if (peek_char('('))
        skip_balanced('(', ')');
      parse_statement();
      if (take_word("else"))
        parse_statement();
      return;
    }
    if (take_word("for")) {
      if (peek_char('('))
        skip_balanced('(', ')');
      parse_statement();
      return;
    }
    if (take_word("do")) {
      parse_statement();
      if (take_word("while") && peek_char('('))
        skip_balanced('(', ')');
      eat(';');
      return;
    }
    if (take_word("return") || take_word("break") || take_word("continue") || take_word("goto") ||
        take_word("case") || take_word("default")) {
      skip_rest(false);
      return;
    }
    if (word_start(cur())) {
      const int line = line_;
      const std::string name = read_word();
      if (eat(':'))
        return;
      if (eat('|')) {
        if (!eat('=')) {
          skip_rest(false);
          return;
        }
        const AbsType dest = lookup(name);
        if (model_ == CModel::Macintosh && is_pointer_value(dest))
          note_high_byte(line, false, true);
        else
          skip_rest(false);
        return;
      }
      if (eat('=')) {
        check_store(lookup(name), line, false);
        return;
      }
    }
    skip_rest(false);
  }

  void one_declarator(const AbsType& spec, bool allow_body)
  {
    Declarator decl = parse_declarator(spec, true);
    if (decl.function && allow_body && peek_char('{')) {
      parse_block(decl.params);
      return;
    }
    if (!decl.function)
      bind(decl.name, decl.type);
    if (eat('=')) {
      const int line = line_;
      if (peek_char('{')) {
        skip_balanced('{', '}');
      } else {
        check_store(decl.type, line, true);
        return;
      }
    }
  }

  void parse_declaration(bool allow_body)
  {
    const bool alias = word_is("typedef");
    const AbsType spec = parse_specs();
    if (peek_char(';')) {
      eat(';');
      return;
    }
    one_declarator(spec, allow_body && !alias);
    while (eat(',')) {
      one_declarator(spec, false);
    }
    eat(';');
  }
};

}  // namespace

C89Report check_c89(const std::string& text, CModel model)
{
  return Parser(text, model).run();
}

}  // namespace codeit
