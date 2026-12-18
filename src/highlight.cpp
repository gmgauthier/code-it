/* SPDX-License-Identifier: Unlicense */

#include "highlight.hpp"

#include "action.hpp"
#include "atari_basic.hpp"
#include "basic.hpp"
#include "m68000.hpp"
#include "mos6502.hpp"

#include <string>

namespace codeit {
namespace {

bool is_space(unsigned char ch)
{
  return ch == ' ' || ch == '\t';
}

bool is_break(unsigned char ch)
{
  return ch == '\n' || ch == '\r';
}

bool is_digit(unsigned char ch)
{
  return ch >= '0' && ch <= '9';
}

bool is_hex(unsigned char ch)
{
  return is_digit(ch) || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
}

bool is_ident_start(unsigned char ch)
{
  return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

bool is_ident(unsigned char ch)
{
  return is_ident_start(ch) || is_digit(ch);
}

bool one_of(const char* const* words, std::size_t count, const std::string& word)
{
  for (std::size_t i = 0; i < count; ++i) {
    if (word == words[i])
      return true;
  }
  return false;
}

bool is_c_keyword(const std::string& word, bool cpp)
{
  static const char* kC[] = {
      "auto",   "break",  "case",     "char",   "const",    "continue", "default",  "do",
      "double", "else",   "enum",     "extern", "float",    "for",      "goto",     "if",
      "int",    "long",   "register", "return", "short",    "signed",   "sizeof",   "static",
      "struct", "switch", "typedef",  "union",  "unsigned", "void",     "volatile", "while"};
  static const char* kCpp[] = {"alignas",     "alignof",  "and",
                               "and_eq",      "asm",      "bitand",
                               "bitor",       "bool",     "catch",
                               "class",       "compl",    "const_cast",
                               "constexpr",   "delete",   "dynamic_cast",
                               "explicit",    "export",   "false",
                               "friend",      "inline",   "mutable",
                               "namespace",   "new",      "not",
                               "not_eq",      "nullptr",  "operator",
                               "or",          "or_eq",    "private",
                               "protected",   "public",   "reinterpret_cast",
                               "static_cast", "template", "this",
                               "throw",       "true",     "try",
                               "typeid",      "typename", "using",
                               "virtual",     "wchar_t",  "xor",
                               "xor_eq"};
  if (one_of(kC, sizeof(kC) / sizeof(kC[0]), word))
    return true;
  return cpp && one_of(kCpp, sizeof(kCpp) / sizeof(kCpp[0]), word);
}

bool is_make_directive(const std::string& word)
{
  static const char* kWords[] = {"include",  "sinclude", "-include", "ifeq",   "ifneq", "ifdef",
                                 "ifndef",   "else",     "endif",    "define", "endef", "export",
                                 "unexport", "override", "undefine", "vpath"};
  return one_of(kWords, sizeof(kWords) / sizeof(kWords[0]), word);
}

void paint(std::vector<unsigned char>& styles, std::size_t from, std::size_t to,
           unsigned char style)
{
  if (to > styles.size())
    to = styles.size();
  for (std::size_t i = from; i < to; ++i)
    styles[i] = style;
}

std::size_t line_end(const std::string& text, std::size_t from)
{
  std::size_t end = from;
  while (end < text.size() && !is_break(static_cast<unsigned char>(text[end])))
    ++end;
  return end;
}

std::size_t past_break(const std::string& text, std::size_t end)
{
  if (end < text.size() && text[end] == '\r')
    ++end;
  if (end < text.size() && text[end] == '\n')
    ++end;
  return end;
}

std::vector<unsigned char> highlight_plain(const std::string& text)
{
  return std::vector<unsigned char>(text.size(), kStyleDefault);
}

bool raw_string_at(const std::string& text, std::size_t i, std::size_t& open, std::string& delim)
{
  if (i >= text.size())
    return false;
  if (i > 0 && is_ident(static_cast<unsigned char>(text[i - 1])))
    return false;
  std::size_t at = i;
  if (text[at] == 'u' && at + 1 < text.size() && text[at + 1] == '8')
    at += 2;
  else if (text[at] == 'u' || text[at] == 'U' || text[at] == 'L')
    ++at;
  if (at >= text.size() || text[at] != 'R' || at + 1 >= text.size() || text[at + 1] != '"')
    return false;
  const std::size_t begin = at + 2;
  std::size_t end = begin;
  while (end < text.size() && end - begin <= 16) {
    const unsigned char ch = static_cast<unsigned char>(text[end]);
    if (ch == '(' || ch == ')' || ch == '"' || ch == '\\' || is_space(ch) || is_break(ch))
      break;
    ++end;
  }
  if (end >= text.size() || text[end] != '(' || end - begin > 16)
    return false;
  delim = text.substr(begin, end - begin);
  open = end;
  return true;
}

std::vector<unsigned char> highlight_c(const std::string& text, bool cpp)
{
  const std::size_t n = text.size();
  std::vector<unsigned char> styles(n, kStyleDefault);
  enum class Mode { Normal, LineComment, BlockComment, String, Char, Raw, Preprocessor };
  Mode mode = Mode::Normal;
  bool only_ws = true;
  bool continued = false;
  std::string delim;
  std::size_t i = 0;
  while (i < n) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (is_break(ch)) {
      const bool stay = mode == Mode::Preprocessor && continued;
      if (mode == Mode::BlockComment || mode == Mode::Raw || stay)
        styles[i] = mode == Mode::Preprocessor ? kStylePreprocessor : kStyleComment;
      else
        styles[i] = kStyleDefault;
      if (mode == Mode::Raw)
        styles[i] = kStyleString;
      if (!stay && mode != Mode::BlockComment && mode != Mode::Raw)
        mode = Mode::Normal;
      continued = false;
      only_ws = true;
      ++i;
      continue;
    }
    if (mode == Mode::LineComment) {
      styles[i] = kStyleComment;
      ++i;
      continue;
    }
    if (mode == Mode::BlockComment) {
      styles[i] = kStyleComment;
      if (ch == '*' && i + 1 < n && text[i + 1] == '/') {
        styles[i + 1] = kStyleComment;
        i += 2;
        mode = Mode::Normal;
        continue;
      }
      ++i;
      continue;
    }
    if (mode == Mode::String || mode == Mode::Char) {
      styles[i] = kStyleString;
      const char quote = mode == Mode::String ? '"' : '\'';
      if (ch == '\\' && i + 1 < n && !is_break(static_cast<unsigned char>(text[i + 1]))) {
        styles[i + 1] = kStyleString;
        i += 2;
        continue;
      }
      ++i;
      if (ch == static_cast<unsigned char>(quote))
        mode = Mode::Normal;
      continue;
    }
    if (mode == Mode::Raw) {
      styles[i] = kStyleString;
      if (ch == ')') {
        const std::size_t tail = i + 1 + delim.size();
        if (tail < n && text.compare(i + 1, delim.size(), delim) == 0 && text[tail] == '"') {
          paint(styles, i, tail + 1, kStyleString);
          i = tail + 1;
          mode = Mode::Normal;
          only_ws = false;
          continue;
        }
      }
      ++i;
      continue;
    }
    if (mode == Mode::Preprocessor) {
      styles[i] = kStylePreprocessor;
      if (ch == '\\') {
        std::size_t look = i + 1;
        while (look < n && is_space(static_cast<unsigned char>(text[look])))
          ++look;
        if (look >= n || is_break(static_cast<unsigned char>(text[look])))
          continued = true;
      }
      ++i;
      continue;
    }
    if (only_ws && ch == '#') {
      mode = Mode::Preprocessor;
      styles[i] = kStylePreprocessor;
      ++i;
      continue;
    }
    if (ch == '/' && i + 1 < n && text[i + 1] == '/') {
      styles[i] = kStyleComment;
      styles[i + 1] = kStyleComment;
      mode = Mode::LineComment;
      only_ws = false;
      i += 2;
      continue;
    }
    if (ch == '/' && i + 1 < n && text[i + 1] == '*') {
      styles[i] = kStyleComment;
      styles[i + 1] = kStyleComment;
      mode = Mode::BlockComment;
      only_ws = false;
      i += 2;
      continue;
    }
    std::size_t raw_open = 0;
    if (cpp && raw_string_at(text, i, raw_open, delim)) {
      paint(styles, i, raw_open + 1, kStyleString);
      i = raw_open + 1;
      mode = Mode::Raw;
      only_ws = false;
      continue;
    }
    if (ch == '"' || ch == '\'') {
      styles[i] = kStyleString;
      mode = ch == '"' ? Mode::String : Mode::Char;
      only_ws = false;
      ++i;
      continue;
    }
    if (is_ident_start(ch)) {
      std::size_t end = i + 1;
      while (end < n && is_ident(static_cast<unsigned char>(text[end])))
        ++end;
      const std::string word = text.substr(i, end - i);
      paint(styles, i, end, is_c_keyword(word, cpp) ? kStyleKeyword : kStyleDefault);
      only_ws = false;
      i = end;
      continue;
    }
    if (is_digit(ch)) {
      std::size_t end = i + 1;
      if (ch == '0' && end < n && (text[end] == 'x' || text[end] == 'X')) {
        ++end;
        while (end < n && is_hex(static_cast<unsigned char>(text[end])))
          ++end;
      } else {
        while (end < n && is_digit(static_cast<unsigned char>(text[end])))
          ++end;
        if (end < n && text[end] == '.' && end + 1 < n &&
            is_digit(static_cast<unsigned char>(text[end + 1]))) {
          ++end;
          while (end < n && is_digit(static_cast<unsigned char>(text[end])))
            ++end;
        }
      }
      while (end < n) {
        const unsigned char suffix = static_cast<unsigned char>(text[end]);
        if (suffix != 'u' && suffix != 'U' && suffix != 'l' && suffix != 'L' && suffix != 'f' &&
            suffix != 'F')
          break;
        ++end;
      }
      paint(styles, i, end, kStyleNumber);
      only_ws = false;
      i = end;
      continue;
    }
    styles[i] = kStyleDefault;
    if (!is_space(ch))
      only_ws = false;
    ++i;
  }
  return styles;
}

std::size_t rule_colon(const std::string& text, std::size_t from, std::size_t end)
{
  int depth = 0;
  for (std::size_t i = from; i < end; ++i) {
    if (depth == 0 && text[i] == '#')
      return std::string::npos;
    if (text[i] == '$' && i + 1 < end && (text[i + 1] == '(' || text[i + 1] == '{')) {
      ++depth;
      ++i;
      continue;
    }
    if (depth > 0 && (text[i] == ')' || text[i] == '}')) {
      --depth;
      continue;
    }
    if (depth == 0 && text[i] == ':') {
      const char next = i + 1 < end ? text[i + 1] : '\0';
      if (next != '=' && next != ':')
        return i;
    }
  }
  return std::string::npos;
}

std::string word_at(const std::string& text, std::size_t from, std::size_t end, std::size_t& stop)
{
  std::size_t i = from;
  if (i < end && (text[i] == '-' || text[i] == '.'))
    ++i;
  while (i < end) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (!is_ident(ch) && ch != '-' && ch != '.')
      break;
    ++i;
  }
  stop = i;
  if (i == from)
    return {};
  return text.substr(from, i - from);
}

std::vector<unsigned char> highlight_make(const std::string& text)
{
  const std::size_t n = text.size();
  std::vector<unsigned char> styles(n, kStyleDefault);
  std::size_t line = 0;
  while (line < n) {
    const std::size_t end = line_end(text, line);
    if (line < end && text[line] == '\t') {
      paint(styles, line, end, kStyleCode);
    } else {
      std::size_t first = line;
      while (first < end && is_space(static_cast<unsigned char>(text[first])))
        ++first;
      std::size_t word_stop = first;
      const std::string first_word = word_at(text, first, end, word_stop);
      const bool directive = is_make_directive(first_word);
      const std::size_t colon = directive ? std::string::npos : rule_colon(text, line, end);
      std::size_t i = line;
      while (i < end) {
        if (text[i] == '#') {
          paint(styles, i, end, kStyleComment);
          break;
        }
        if (text[i] == '$' && i + 1 < end && (text[i + 1] == '(' || text[i + 1] == '{')) {
          const char close = text[i + 1] == '(' ? ')' : '}';
          std::size_t stop = i + 2;
          while (stop < end && text[stop] != close)
            ++stop;
          if (stop < end)
            ++stop;
          paint(styles, i, stop, kStylePreprocessor);
          i = stop;
          continue;
        }
        if (is_ident_start(static_cast<unsigned char>(text[i])) || text[i] == '-' ||
            text[i] == '.') {
          std::size_t stop = i;
          const std::string word = word_at(text, i, end, stop);
          if (directive && is_make_directive(word))
            paint(styles, i, stop, kStyleKeyword);
          else if (colon != std::string::npos && i < colon)
            paint(styles, i, stop, kStyleHeading);
          i = stop;
          continue;
        }
        if (colon != std::string::npos && i < colon)
          styles[i] = kStyleHeading;
        ++i;
      }
    }
    line = past_break(text, end);
  }
  return styles;
}

bool fence_marker(const std::string& text, std::size_t from, std::size_t end, char& mark,
                  int& count)
{
  std::size_t i = from;
  int spaces = 0;
  while (i < end && text[i] == ' ' && spaces < 4) {
    ++i;
    ++spaces;
  }
  if (spaces > 3 || i >= end)
    return false;
  const char ch = text[i];
  if (ch != '`' && ch != '~')
    return false;
  int run = 0;
  while (i + static_cast<std::size_t>(run) < end && text[i + static_cast<std::size_t>(run)] == ch)
    ++run;
  if (run < 3)
    return false;
  mark = ch;
  count = run;
  return true;
}

bool atx_heading(const std::string& text, std::size_t from, std::size_t end)
{
  std::size_t i = from;
  int spaces = 0;
  while (i < end && text[i] == ' ' && spaces < 4) {
    ++i;
    ++spaces;
  }
  if (spaces > 3 || i >= end || text[i] != '#')
    return false;
  int hashes = 0;
  while (hashes < 7 && i + static_cast<std::size_t>(hashes) < end &&
         text[i + static_cast<std::size_t>(hashes)] == '#')
    ++hashes;
  if (hashes < 1 || hashes > 6)
    return false;
  const std::size_t after = i + static_cast<std::size_t>(hashes);
  return after == end || text[after] == ' ' || text[after] == '\t';
}

std::vector<unsigned char> highlight_markdown(const std::string& text)
{
  const std::size_t n = text.size();
  std::vector<unsigned char> styles(n, kStyleDefault);
  bool in_fence = false;
  char fence = 0;
  int fence_len = 0;
  std::size_t line = 0;
  while (line < n) {
    const std::size_t end = line_end(text, line);
    char mark = 0;
    int count = 0;
    if (fence_marker(text, line, end, mark, count)) {
      if (!in_fence) {
        in_fence = true;
        fence = mark;
        fence_len = count;
        paint(styles, line, end, kStyleCode);
      } else if (mark == fence && count >= fence_len) {
        in_fence = false;
        paint(styles, line, end, kStyleCode);
      } else if (in_fence) {
        paint(styles, line, end, kStyleCode);
      }
    } else if (in_fence) {
      paint(styles, line, end, kStyleCode);
    } else if (atx_heading(text, line, end)) {
      paint(styles, line, end, kStyleHeading);
    } else {
      std::size_t i = line;
      while (i < end) {
        if (text[i] != '`') {
          ++i;
          continue;
        }
        int run = 0;
        while (i + static_cast<std::size_t>(run) < end &&
               text[i + static_cast<std::size_t>(run)] == '`')
          ++run;
        std::size_t k = i + static_cast<std::size_t>(run);
        bool found = false;
        while (k < end) {
          if (text[k] != '`') {
            ++k;
            continue;
          }
          int close = 0;
          while (k + static_cast<std::size_t>(close) < end &&
                 text[k + static_cast<std::size_t>(close)] == '`')
            ++close;
          if (close == run) {
            k += static_cast<std::size_t>(close);
            found = true;
            break;
          }
          k += static_cast<std::size_t>(close);
        }
        if (!found) {
          ++i;
          continue;
        }
        paint(styles, i, k, kStyleCode);
        i = k;
      }
    }
    line = past_break(text, end);
  }
  return styles;
}

std::size_t skip_line_space(const std::string& text, std::size_t i, std::size_t end)
{
  while (i < end && is_space(static_cast<unsigned char>(text[i])))
    ++i;
  return i;
}

bool same_word(const std::string& text, std::size_t from, std::size_t to, const char* word)
{
  std::size_t n = 0;
  while (word[n] != '\0')
    ++n;
  if (to < from || to - from != n)
    return false;
  for (std::size_t i = 0; i < n; ++i) {
    unsigned char ch = static_cast<unsigned char>(text[from + i]);
    if (ch >= 'a' && ch <= 'z')
      ch = static_cast<unsigned char>(ch - 'a' + 'A');
    if (ch != static_cast<unsigned char>(word[i]))
      return false;
  }
  return true;
}

std::size_t read_ident(const std::string& text, std::size_t i, std::size_t end)
{
  while (i < end && is_ident(static_cast<unsigned char>(text[i])))
    ++i;
  return i;
}

void paint_rmaker_numbers(const std::string& text, std::size_t i, std::size_t end,
                          std::vector<unsigned char>& styles)
{
  while (i < end) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (ch == '$' && i + 1 < end && is_hex(static_cast<unsigned char>(text[i + 1]))) {
      const std::size_t begin = i++;
      while (i < end && is_hex(static_cast<unsigned char>(text[i])))
        ++i;
      paint(styles, begin, i, kStyleNumber);
      continue;
    }
    if ((ch == '-' || ch == '+') && i + 1 < end &&
        is_digit(static_cast<unsigned char>(text[i + 1]))) {
      const std::size_t begin = i++;
      while (i < end && is_digit(static_cast<unsigned char>(text[i])))
        ++i;
      paint(styles, begin, i, kStyleNumber);
      continue;
    }
    if (is_digit(ch)) {
      const std::size_t begin = i++;
      while (i < end && is_digit(static_cast<unsigned char>(text[i])))
        ++i;
      paint(styles, begin, i, kStyleNumber);
      continue;
    }
    ++i;
  }
}

void paint_rmaker_hex(const std::string& text, std::size_t i, std::size_t end,
                      std::vector<unsigned char>& styles)
{
  while (i < end) {
    if (is_hex(static_cast<unsigned char>(text[i]))) {
      const std::size_t begin = i++;
      while (i < end && is_hex(static_cast<unsigned char>(text[i])))
        ++i;
      paint(styles, begin, i, kStyleNumber);
      continue;
    }
    ++i;
  }
}

bool rmaker_data_letter(unsigned char ch)
{
  if (ch >= 'a' && ch <= 'z')
    ch = static_cast<unsigned char>(ch - 'a' + 'A');
  return ch == 'B' || ch == 'W' || ch == 'L' || ch == 'H' || ch == 'P' || ch == 'S' || ch == 'I' ||
         ch == 'C';
}

void paint_rmaker_line(const std::string& text, std::size_t line, std::size_t end,
                       std::vector<unsigned char>& styles, bool& seen_file)
{
  std::size_t i = skip_line_space(text, line, end);
  if (i >= end)
    return;
  if (text[i] == '*') {
    paint(styles, i, end, kStyleComment);
    return;
  }
  const std::size_t word = read_ident(text, i, end);
  if (same_word(text, i, word, "TYPE")) {
    paint(styles, i, word, kStyleKeyword);
    i = skip_line_space(text, word, end);
    const std::size_t type_begin = i;
    while (i < end && (is_ident(static_cast<unsigned char>(text[i])) || text[i] == '#'))
      ++i;
    if (i > type_begin)
      paint(styles, type_begin, i, kStyleKeyword);
    i = skip_line_space(text, i, end);
    if (i < end && text[i] == '=') {
      i = skip_line_space(text, i + 1, end);
      const std::size_t form = read_ident(text, i, end);
      if (same_word(text, i, form, "GNRL"))
        paint(styles, i, form, kStyleKeyword);
    }
    return;
  }
  if (text[i] == '.' && i + 1 < end &&
      rmaker_data_letter(static_cast<unsigned char>(text[i + 1]))) {
    const std::size_t after = i + 2;
    const bool one = after >= end || !is_ident(static_cast<unsigned char>(text[after]));
    if (one) {
      paint(styles, i, after, kStylePreprocessor);
      unsigned char kind = static_cast<unsigned char>(text[i + 1]);
      if (kind >= 'a' && kind <= 'z')
        kind = static_cast<unsigned char>(kind - 'a' + 'A');
      i = skip_line_space(text, after, end);
      if (kind == 'H')
        paint_rmaker_hex(text, i, end, styles);
      else if (kind == 'P' || kind == 'S')
        paint(styles, i, end, kStyleString);
      else
        paint_rmaker_numbers(text, i, end, styles);
      return;
    }
  }
  if (text[i] == ',') {
    paint_rmaker_numbers(text, i, end, styles);
    return;
  }
  if (!seen_file) {
    std::size_t last = end;
    while (last > i && is_space(static_cast<unsigned char>(text[last - 1])))
      --last;
    paint(styles, i, last, kStyleHeading);
    seen_file = true;
    return;
  }
  paint_rmaker_numbers(text, i, end, styles);
}

std::vector<unsigned char> highlight_rmaker(const std::string& text)
{
  std::vector<unsigned char> styles(text.size(), kStyleDefault);
  bool seen_file = false;
  std::size_t start = 0;
  while (start < text.size()) {
    std::size_t stop = text.find('\n', start);
    if (stop == std::string::npos)
      stop = text.size();
    std::size_t end = stop;
    if (end > start && text[end - 1] == '\r')
      --end;
    paint_rmaker_line(text, start, end, styles, seen_file);
    if (stop == text.size())
      break;
    start = stop + 1;
  }
  return styles;
}

}  // namespace

bool try_highlight_source(Language language, const std::string& text,
                          std::vector<unsigned char>& styles);

std::vector<unsigned char> highlight(Language language, const std::string& text)
{
  if (language == Language::C89)
    return highlight_c(text, false);
  if (language == Language::Cpp)
    return highlight_c(text, true);
  if (language == Language::Make)
    return highlight_make(text);
  if (language == Language::Markdown)
    return highlight_markdown(text);
  if (language == Language::AtariBasic)
    return highlight_atari_basic(text);
  if (language == Language::Mos6502)
    return highlight_mos6502(text);
  if (language == Language::Action)
    return highlight_action(text);
  if (language == Language::M68000)
    return highlight_m68000(text);
  if (language == Language::RMaker)
    return highlight_rmaker(text);
  if (is_basic(language))
    return highlight_basic(text, basic_dialect(language));
  std::vector<unsigned char> styles;
  if (try_highlight_source(language, text, styles))
    return styles;
  return highlight_plain(text);
}

}  // namespace codeit
