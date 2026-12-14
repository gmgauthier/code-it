/* SPDX-License-Identifier: Unlicense */

#include "mos6502.hpp"

#include "highlight.hpp"

#include <string>
#include <vector>

namespace codeit {
namespace {

constexpr unsigned kImplied = 1u << 0;
constexpr unsigned kAccum = 1u << 1;
constexpr unsigned kImmediate = 1u << 2;
constexpr unsigned kDirect = 1u << 3;
constexpr unsigned kIndexX = 1u << 4;
constexpr unsigned kIndexY = 1u << 5;
constexpr unsigned kIndirect = 1u << 6;
constexpr unsigned kIndexInd = 1u << 7;
constexpr unsigned kIndIndex = 1u << 8;
constexpr unsigned kZpIndirect = 1u << 9;
constexpr unsigned kJumpX = 1u << 10;
constexpr unsigned kRelative = 1u << 11;

constexpr unsigned kAlu = kImmediate | kDirect | kIndexX | kIndexY | kIndexInd | kIndIndex;
constexpr unsigned kSta = kDirect | kIndexX | kIndexY | kIndexInd | kIndIndex;
constexpr unsigned kShift = kAccum | kDirect | kIndexX;
constexpr unsigned kInc = kDirect | kIndexX;

struct Op {
  const char* name;
  unsigned nmos;
  unsigned cmos;
};

const Op kOps[] = {
    {"ADC", kAlu, kZpIndirect},
    {"AND", kAlu, kZpIndirect},
    {"ASL", kShift, 0},
    {"BCC", kRelative, 0},
    {"BCS", kRelative, 0},
    {"BEQ", kRelative, 0},
    {"BIT", kDirect, kImmediate | kIndexX},
    {"BMI", kRelative, 0},
    {"BNE", kRelative, 0},
    {"BPL", kRelative, 0},
    {"BRA", 0, kRelative},
    {"BRK", kImplied, 0},
    {"BVC", kRelative, 0},
    {"BVS", kRelative, 0},
    {"CLC", kImplied, 0},
    {"CLD", kImplied, 0},
    {"CLI", kImplied, 0},
    {"CLV", kImplied, 0},
    {"CMP", kAlu, kZpIndirect},
    {"CPX", kImmediate | kDirect, 0},
    {"CPY", kImmediate | kDirect, 0},
    {"DEC", kInc, kAccum},
    {"DEX", kImplied, 0},
    {"DEY", kImplied, 0},
    {"EOR", kAlu, kZpIndirect},
    {"INC", kInc, kAccum},
    {"INX", kImplied, 0},
    {"INY", kImplied, 0},
    {"JMP", kDirect | kIndirect, kJumpX},
    {"JSR", kDirect, 0},
    {"LDA", kAlu, kZpIndirect},
    {"LDX", kImmediate | kDirect | kIndexY, 0},
    {"LDY", kImmediate | kDirect | kIndexX, 0},
    {"LSR", kShift, 0},
    {"NOP", kImplied, 0},
    {"ORA", kAlu, kZpIndirect},
    {"PHA", kImplied, 0},
    {"PHP", kImplied, 0},
    {"PHX", 0, kImplied},
    {"PHY", 0, kImplied},
    {"PLA", kImplied, 0},
    {"PLP", kImplied, 0},
    {"PLX", 0, kImplied},
    {"PLY", 0, kImplied},
    {"ROL", kShift, 0},
    {"ROR", kShift, 0},
    {"RTI", kImplied, 0},
    {"RTS", kImplied, 0},
    {"SBC", kAlu, kZpIndirect},
    {"SEC", kImplied, 0},
    {"SED", kImplied, 0},
    {"SEI", kImplied, 0},
    {"STA", kSta, kZpIndirect},
    {"STP", 0, kImplied},
    {"STX", kDirect | kIndexY, 0},
    {"STY", kDirect | kIndexX, 0},
    {"STZ", 0, kDirect | kIndexX},
    {"TAX", kImplied, 0},
    {"TAY", kImplied, 0},
    {"TRB", 0, kDirect},
    {"TSB", 0, kDirect},
    {"TSX", kImplied, 0},
    {"TXA", kImplied, 0},
    {"TXS", kImplied, 0},
    {"TYA", kImplied, 0},
    {"WAI", 0, kImplied},
};

const char* kDirectives[] = {
    "BYTE",  "SBYTE", "CBYTE",   "DBYTE", "WORD", "FLOAT", "IF",  "ELSE", "ENDIF",
    "END",   "ERROR", "INCLUDE", "LOCAL", "OPT",  "PAGE",  "SET", "TAB",  "TITLE",
    "MACRO", "ENDM",  "AND",     "OR",    "NOT",  "DEF",   "REF",
};

const char* kUnknown = "Unknown mnemonic.";
const char* kMode = "That addressing mode is not legal.";
const char* kCmos = "That needs the 65C02.";
const char* kUnchecked = "Unchecked.";

enum class Shape { Empty, Accum, Imm, Direct, IndexX, IndexY, Paren, ParenX, ParenY, Bad };

enum class Fit { Ok, NeedsCmos, Illegal };

bool is_space(unsigned char c)
{
  return c == ' ' || c == '\t';
}

bool is_digit(unsigned char c)
{
  return c >= '0' && c <= '9';
}

bool is_letter(unsigned char c)
{
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool is_ident_start(unsigned char c)
{
  return is_letter(c) || c == '_' || c == '?';
}

bool is_ident(unsigned char c)
{
  return is_ident_start(c) || is_digit(c);
}

std::string upper_copy(std::string text)
{
  for (char& ch : text) {
    const unsigned char c = static_cast<unsigned char>(ch);
    if (c >= 'a' && c <= 'z')
      ch = static_cast<char>(c - 'a' + 'A');
  }
  return text;
}

void skip_space(const std::string& text, std::size_t& i)
{
  while (i < text.size() && is_space(static_cast<unsigned char>(text[i])))
    ++i;
}

std::string trim_copy(const std::string& text)
{
  std::size_t begin = 0;
  while (begin < text.size() && is_space(static_cast<unsigned char>(text[begin])))
    ++begin;
  std::size_t end = text.size();
  while (end > begin && is_space(static_cast<unsigned char>(text[end - 1])))
    --end;
  return text.substr(begin, end - begin);
}

std::string read_ident(const std::string& text, std::size_t& i)
{
  if (i >= text.size() || !is_ident_start(static_cast<unsigned char>(text[i])))
    return {};
  const std::size_t begin = i++;
  while (i < text.size() && is_ident(static_cast<unsigned char>(text[i])))
    ++i;
  return upper_copy(text.substr(begin, i - begin));
}

const Op* find_op(const std::string& word)
{
  for (const Op& op : kOps) {
    if (word == op.name)
      return &op;
  }
  return nullptr;
}

bool is_directive(const std::string& word)
{
  for (const char* name : kDirectives) {
    if (word == name)
      return true;
  }
  return false;
}

bool is_macro_name(const std::vector<std::string>& macros, const std::string& word)
{
  for (const std::string& name : macros) {
    if (name == word)
      return true;
  }
  return false;
}

std::string strip_comment(const std::string& line)
{
  bool quote = false;
  for (std::size_t i = 0; i < line.size(); ++i) {
    if (quote) {
      if (line[i] == '"') {
        if (i + 1 < line.size() && line[i + 1] == '"')
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (line[i] == '"')
      quote = true;
    else if (line[i] == '\'') {
      if (i + 1 < line.size())
        ++i;
    } else if (line[i] == ';')
      return line.substr(0, i);
  }
  return line;
}

void strip_line_number(std::string& text)
{
  std::size_t i = 0;
  skip_space(text, i);
  const std::size_t digits = i;
  while (i < text.size() && is_digit(static_cast<unsigned char>(text[i])))
    ++i;
  if (i == digits)
    return;
  if (i < text.size() && !is_space(static_cast<unsigned char>(text[i])))
    return;
  text.erase(0, i);
}

bool text_ok(const std::string& raw)
{
  const std::string text = trim_copy(raw);
  if (text.empty())
    return false;
  int paren = 0;
  bool quote = false;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (quote) {
      if (text[i] == '"') {
        if (i + 1 < text.size() && text[i + 1] == '"')
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (text[i] == '"')
      quote = true;
    else if (text[i] == '\'') {
      if (i + 1 < text.size())
        ++i;
    } else if (text[i] == '(')
      ++paren;
    else if (text[i] == ')') {
      if (paren == 0)
        return false;
      --paren;
    }
  }
  return !quote && paren == 0;
}

std::size_t matching_paren(const std::string& text)
{
  if (text.empty() || text[0] != '(')
    return std::string::npos;
  int depth = 0;
  bool quote = false;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (quote) {
      if (text[i] == '"') {
        if (i + 1 < text.size() && text[i + 1] == '"')
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (text[i] == '"')
      quote = true;
    else if (text[i] == '\'') {
      if (i + 1 < text.size())
        ++i;
    } else if (text[i] == '(')
      ++depth;
    else if (text[i] == ')') {
      --depth;
      if (depth == 0)
        return i;
    }
  }
  return std::string::npos;
}

std::size_t last_comma(const std::string& text)
{
  int paren = 0;
  bool quote = false;
  std::size_t found = std::string::npos;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (quote) {
      if (text[i] == '"') {
        if (i + 1 < text.size() && text[i + 1] == '"')
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (text[i] == '"')
      quote = true;
    else if (text[i] == '\'') {
      if (i + 1 < text.size())
        ++i;
    } else if (text[i] == '(')
      ++paren;
    else if (text[i] == ')') {
      if (paren > 0)
        --paren;
    } else if (text[i] == ',' && paren == 0)
      found = i;
  }
  return found;
}

std::string index_suffix(const std::string& text)
{
  const std::string suffix = upper_copy(trim_copy(text));
  if (!suffix.empty() && suffix[0] == ',')
    return trim_copy(suffix.substr(1));
  return suffix;
}

Shape parse_operand(const std::string& raw)
{
  const std::string text = trim_copy(raw);
  if (text.empty())
    return Shape::Empty;
  if (text[0] == '#')
    return text_ok(text.substr(1)) ? Shape::Imm : Shape::Bad;
  if (upper_copy(text) == "A")
    return Shape::Accum;
  if (text[0] == '(') {
    const std::size_t close = matching_paren(text);
    if (close == std::string::npos)
      return Shape::Bad;
    const std::string inner = text.substr(1, close - 1);
    const std::string after = trim_copy(text.substr(close + 1));
    if (after.empty()) {
      const std::size_t comma = last_comma(inner);
      if (comma == std::string::npos)
        return text_ok(inner) ? Shape::Paren : Shape::Bad;
      if (index_suffix(inner.substr(comma)) == "X" && text_ok(inner.substr(0, comma)))
        return Shape::ParenX;
      return Shape::Bad;
    }
    if (index_suffix(after) == "Y" && after[0] == ',' && text_ok(inner))
      return Shape::ParenY;
    return Shape::Bad;
  }
  const std::size_t comma = last_comma(text);
  if (comma == std::string::npos)
    return text_ok(text) ? Shape::Direct : Shape::Bad;
  const std::string suffix = index_suffix(text.substr(comma));
  if (!text_ok(text.substr(0, comma)))
    return Shape::Bad;
  if (suffix == "X")
    return Shape::IndexX;
  if (suffix == "Y")
    return Shape::IndexY;
  return Shape::Bad;
}

Fit fit_one(unsigned nmos, unsigned cmos, bool enabled, unsigned flag)
{
  const unsigned allowed = enabled ? (nmos | cmos) : nmos;
  if ((allowed & flag) != 0)
    return Fit::Ok;
  if ((cmos & flag) != 0)
    return Fit::NeedsCmos;
  return Fit::Illegal;
}

Fit prefer(Fit left, Fit right)
{
  if (left == Fit::Ok || right == Fit::Ok)
    return Fit::Ok;
  if (left == Fit::NeedsCmos || right == Fit::NeedsCmos)
    return Fit::NeedsCmos;
  return Fit::Illegal;
}

Fit match_shape(const Op& op, Shape shape, bool enabled)
{
  const unsigned allowed = enabled ? (op.nmos | op.cmos) : op.nmos;
  if (shape == Shape::Bad)
    return Fit::Illegal;
  if (shape == Shape::Empty) {
    if ((allowed & kImplied) != 0)
      return Fit::Ok;
    if ((op.nmos & kAccum) != 0)
      return Fit::Ok;
    return Fit::Illegal;
  }
  if (shape == Shape::Accum) {
    if (((op.nmos | op.cmos) & kAccum) != 0)
      return fit_one(op.nmos, op.cmos, enabled, kAccum);
    return fit_one(op.nmos, op.cmos, enabled, kDirect);
  }
  if (shape == Shape::Imm)
    return fit_one(op.nmos, op.cmos, enabled, kImmediate);
  if (shape == Shape::Direct)
    return prefer(fit_one(op.nmos, op.cmos, enabled, kDirect),
                  fit_one(op.nmos, op.cmos, enabled, kRelative));
  if (shape == Shape::IndexX)
    return fit_one(op.nmos, op.cmos, enabled, kIndexX);
  if (shape == Shape::IndexY)
    return fit_one(op.nmos, op.cmos, enabled, kIndexY);
  if (shape == Shape::Paren)
    return prefer(fit_one(op.nmos, op.cmos, enabled, kIndirect),
                  fit_one(op.nmos, op.cmos, enabled, kZpIndirect));
  if (shape == Shape::ParenX)
    return prefer(fit_one(op.nmos, op.cmos, enabled, kIndexInd),
                  fit_one(op.nmos, op.cmos, enabled, kJumpX));
  if (shape == Shape::ParenY)
    return fit_one(op.nmos, op.cmos, enabled, kIndIndex);
  return Fit::Illegal;
}

void add_note(std::vector<AsmNote>& notes, int line, const char* message)
{
  AsmNote note;
  note.line = line;
  note.message = message;
  notes.push_back(std::move(note));
}

std::string directive_name(const std::string& stmt)
{
  std::string text = trim_copy(stmt);
  if (text.empty())
    return {};
  if (text[0] != '.') {
    std::size_t i = 0;
    const std::string word = read_ident(text, i);
    if (word.empty())
      return {};
    if (i < text.size() && text[i] == ':')
      ++i;
    skip_space(text, i);
    text = trim_copy(text.substr(i));
  }
  if (text.empty() || text[0] != '.')
    return {};
  std::size_t i = 1;
  skip_space(text, i);
  return read_ident(text, i);
}

bool enable_cmos(const std::string& args)
{
  std::string token;
  auto consider = [&](const std::string& word) {
    if (upper_copy(trim_copy(word)) == "65C02")
      token = "65C02";
  };
  std::string current;
  for (char ch : args) {
    if (ch == ',' || is_space(static_cast<unsigned char>(ch))) {
      consider(current);
      current.clear();
    } else {
      current.push_back(ch);
    }
  }
  consider(current);
  return token == "65C02";
}

const char* fit_message(Fit fit)
{
  if (fit == Fit::Ok)
    return nullptr;
  if (fit == Fit::NeedsCmos)
    return kCmos;
  return kMode;
}

void check_operation(const std::string& stmt, bool& cmos, int& macro_depth,
                     std::vector<std::string>& macros, int line, std::vector<AsmNote>& notes)
{
  const std::string text = trim_copy(stmt);
  if (text.empty())
    return;
  if (text[0] == '*' && (text.size() == 1 || text[1] != '='))
    return;
  if (text.compare(0, 2, "*=") == 0 || text.compare(0, 2, ".=") == 0)
    return;
  if (text[0] == '=')
    return;
  if (text[0] == '.') {
    std::size_t i = 1;
    skip_space(text, i);
    const std::string name = read_ident(text, i);
    if (!is_directive(name)) {
      add_note(notes, line, kUnknown);
      return;
    }
    if (name == "OPT" && enable_cmos(text.substr(i)))
      cmos = true;
    if (name == "MACRO") {
      std::size_t at = i;
      skip_space(text, at);
      const std::string macro = read_ident(text, at);
      if (!macro.empty())
        macros.push_back(macro);
      add_note(notes, line, kUnchecked);
      ++macro_depth;
    }
    return;
  }

  std::size_t i = 0;
  const std::string mnemonic = read_ident(text, i);
  if (mnemonic.empty()) {
    add_note(notes, line, kUnknown);
    return;
  }
  const Op* op = find_op(mnemonic);
  if (op == nullptr) {
    if (is_macro_name(macros, mnemonic))
      add_note(notes, line, kUnchecked);
    else
      add_note(notes, line, kUnknown);
    return;
  }
  if (op->nmos == 0 && !cmos) {
    add_note(notes, line, kCmos);
    return;
  }
  skip_space(text, i);
  const Fit fit = match_shape(*op, parse_operand(text.substr(i)), cmos);
  if (const char* message = fit_message(fit))
    add_note(notes, line, message);
}

void check_statement(const std::string& stmt, bool& cmos, int& macro_depth,
                     std::vector<std::string>& macros, int line, std::vector<AsmNote>& notes)
{
  const std::string text = trim_copy(stmt);
  if (text.empty())
    return;
  if (macro_depth > 0) {
    if (directive_name(text) == "ENDM")
      --macro_depth;
    return;
  }
  if (text[0] == '.' || text[0] == '*' || text[0] == '=') {
    check_operation(text, cmos, macro_depth, macros, line, notes);
    return;
  }
  std::size_t i = 0;
  const std::string word = read_ident(text, i);
  if (!word.empty() && find_op(word) == nullptr && !is_macro_name(macros, word)) {
    if (i < text.size() && text[i] == ':')
      ++i;
    skip_space(text, i);
    const std::string rest = trim_copy(text.substr(i));
    const bool operation = !rest.empty() && (rest[0] == '.' || rest[0] == '*' || rest[0] == '=' ||
                                             is_ident_start(static_cast<unsigned char>(rest[0])));
    if (rest.empty() || rest[0] == '=')
      return;
    if (operation) {
      check_operation(rest, cmos, macro_depth, macros, line, notes);
      return;
    }
  }
  check_operation(text, cmos, macro_depth, macros, line, notes);
}

void paint_range(std::vector<unsigned char>& styles, std::size_t begin, std::size_t end,
                 unsigned char style)
{
  for (std::size_t i = begin; i < end && i < styles.size(); ++i)
    styles[i] = style;
}

void paint_line(const std::string& text, std::size_t begin, std::size_t end,
                std::vector<unsigned char>& styles)
{
  std::size_t i = begin;
  while (i < end && is_space(static_cast<unsigned char>(text[i])))
    ++i;
  std::size_t number = i;
  while (number < end && is_digit(static_cast<unsigned char>(text[number])))
    ++number;
  if (number > i && (number == end || is_space(static_cast<unsigned char>(text[number])))) {
    paint_range(styles, i, number, kStyleNumber);
    i = number;
    while (i < end && is_space(static_cast<unsigned char>(text[i])))
      ++i;
  }
  if (i >= end)
    return;
  if (text[i] == ';' || (text[i] == '*' && (i + 1 >= end || text[i + 1] != '='))) {
    paint_range(styles, i, end, kStyleComment);
    return;
  }
  while (i < end) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (ch == ';') {
      paint_range(styles, i, end, kStyleComment);
      return;
    }
    if (ch == '"') {
      const std::size_t start = i++;
      while (i < end) {
        if (text[i] == '"') {
          if (i + 1 < end && text[i + 1] == '"')
            i += 2;
          else {
            ++i;
            break;
          }
        } else {
          ++i;
        }
      }
      paint_range(styles, start, i, kStyleString);
      continue;
    }
    if (ch == '\'') {
      const std::size_t start = i++;
      if (i < end)
        ++i;
      paint_range(styles, start, i, kStyleString);
      continue;
    }
    if (ch == '$') {
      const std::size_t start = i++;
      while (i < end) {
        const unsigned char hex = static_cast<unsigned char>(text[i]);
        const bool digit = is_digit(hex);
        const bool letter = (hex >= 'A' && hex <= 'F') || (hex >= 'a' && hex <= 'f');
        if (!digit && !letter)
          break;
        ++i;
      }
      paint_range(styles, start, i, kStyleNumber);
      continue;
    }
    if (ch == '%') {
      std::size_t j = i + 1;
      while (j < end && (text[j] == '0' || text[j] == '1'))
        ++j;
      if (j > i + 1) {
        paint_range(styles, i, j, kStyleNumber);
        i = j;
        continue;
      }
    }
    if (is_digit(ch)) {
      const std::size_t start = i++;
      while (i < end && is_digit(static_cast<unsigned char>(text[i])))
        ++i;
      paint_range(styles, start, i, kStyleNumber);
      continue;
    }
    if ((ch == '*' || ch == '.') && i + 1 < end && text[i + 1] == '=') {
      paint_range(styles, i, i + 2, kStylePreprocessor);
      i += 2;
      continue;
    }
    if (ch == '.') {
      std::size_t j = i + 1;
      while (j < end && is_space(static_cast<unsigned char>(text[j])))
        ++j;
      std::size_t at = j;
      const std::string name = read_ident(text, at);
      if (is_directive(name)) {
        paint_range(styles, i, at, kStylePreprocessor);
        i = at;
        continue;
      }
    }
    if (is_ident_start(ch)) {
      const std::size_t start = i;
      const std::string word = read_ident(text, i);
      if (find_op(word) != nullptr)
        paint_range(styles, start, i, kStyleKeyword);
      continue;
    }
    ++i;
  }
}

}  // namespace

std::vector<AsmNote> check_mos6502(const std::string& text)
{
  std::vector<AsmNote> notes;
  std::vector<std::string> macros;
  bool cmos = false;
  int macro_depth = 0;
  std::size_t start = 0;
  int editor_line = 1;
  while (start <= text.size()) {
    std::size_t stop = text.find('\n', start);
    if (stop == std::string::npos)
      stop = text.size();
    std::string line = text.substr(start, stop - start);
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const bool trailing = stop == text.size() && line.empty() && start != 0;
    if (!trailing && !line.empty()) {
      line = strip_comment(line);
      strip_line_number(line);
      check_statement(trim_copy(line), cmos, macro_depth, macros, editor_line, notes);
    }
    if (stop == text.size())
      break;
    start = stop + 1;
    ++editor_line;
  }
  return notes;
}

std::vector<unsigned char> highlight_mos6502(const std::string& text)
{
  std::vector<unsigned char> styles(text.size(), kStyleDefault);
  std::size_t start = 0;
  while (start < text.size()) {
    std::size_t stop = text.find('\n', start);
    if (stop == std::string::npos)
      stop = text.size();
    paint_line(text, start, stop, styles);
    if (stop == text.size())
      break;
    start = stop + 1;
  }
  return styles;
}

}  // namespace codeit
