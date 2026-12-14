/* SPDX-License-Identifier: Unlicense */

#include "action.hpp"

#include "highlight.hpp"

#include <string>
#include <vector>

namespace codeit {
namespace {

const char* kReserved[] = {
    "IF",   "THEN",  "ELSE",  "ELSEIF",  "FI",     "DO",     "OD",     "FOR",     "TO",
    "STEP", "WHILE", "UNTIL", "EXIT",    "RETURN", "PROC",   "FUNC",   "BYTE",    "CARD",
    "INT",  "CHAR",  "ARRAY", "POINTER", "TYPE",   "MODULE", "DEFINE", "INCLUDE", "SET",
    "AND",  "OR",    "XOR",   "LSH",     "RSH",    "MOD",
};

const char* kDirectives[] = {"DEFINE", "INCLUDE", "SET", "MODULE"};

const char* kLibrary[] = {
    "PRINT",   "PRINTE",   "PRINTD",  "PRINTDE",  "PRINTB",    "PRINTBE",  "PRINTBD", "PRINTBDE",
    "PRINTC",  "PRINTCE",  "PRINTCD", "PRINTCDE", "PRINTI",    "PRINTIE",  "PRINTID", "PRINTIDE",
    "PRINTF",  "PUT",      "PUTE",    "PUTD",     "PUTDE",     "INPUTB",   "INPUTC",  "INPUTI",
    "INPUTBD", "INPUTCD",  "INPUTID", "INPUTS",   "INPUTSD",   "INPUTMD",  "GETD",    "OPEN",
    "CLOSE",   "XIO",      "NOTE",    "POINT",    "GRAPHICS",  "SETCOLOR", "PLOT",    "DRAWTO",
    "FILL",    "POSITION", "LOCATE",  "SOUND",    "SNDRST",    "PADDLE",   "PTRIG",   "STICK",
    "STRIG",   "SCOMPARE", "SCOPY",   "SCOPYS",   "SASSIGN",   "STRB",     "STRC",    "STRI",
    "VALB",    "VALC",     "VALI",    "RAND",     "BREAK",     "ERROR",    "PEEK",    "PEEKC",
    "POKE",    "POKEC",    "ZERO",    "SETBLOCK", "MOVEBLOCK", "COLOR",    "DEVICE",  "TRACE",
    "LIST",    "EOF",
};

const char* kIfOpen = "IF without FI.";
const char* kDoOpen = "DO without OD.";
const char* kFi = "FI without IF.";
const char* kOd = "OD without DO.";
const char* kElseIf = "ELSEIF without IF.";
const char* kElse = "ELSE without IF.";
const char* kIfThen = "IF needs THEN.";
const char* kElseIfThen = "ELSEIF needs THEN.";
const char* kProc = "PROC needs a name.";
const char* kFunc = "FUNC needs a name.";
const char* kByte = "BYTE needs a name.";
const char* kCard = "CARD needs a name.";
const char* kInt = "INT needs a name.";
const char* kChar = "CHAR needs a name.";

enum class Pending { None, If, ElseIf };

struct OpenBlock {
  bool is_if = false;
  int line = 0;
};

bool is_digit(unsigned char c)
{
  return c >= '0' && c <= '9';
}

bool is_letter(unsigned char c)
{
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool is_ident(unsigned char c)
{
  return is_letter(c) || is_digit(c);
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

bool in_list(const char* const* table, std::size_t count, const std::string& word)
{
  for (std::size_t i = 0; i < count; ++i) {
    if (word == table[i])
      return true;
  }
  return false;
}

bool is_reserved(const std::string& word)
{
  return in_list(kReserved, sizeof kReserved / sizeof kReserved[0], word);
}

bool is_directive(const std::string& word)
{
  return in_list(kDirectives, sizeof kDirectives / sizeof kDirectives[0], word);
}

bool is_library(const std::string& word)
{
  return in_list(kLibrary, sizeof kLibrary / sizeof kLibrary[0], word);
}

bool is_name(const std::string& word)
{
  return !word.empty() && !is_reserved(word);
}

bool is_type(const std::string& word)
{
  return word == "BYTE" || word == "CARD" || word == "INT" || word == "CHAR";
}

const char* type_message(const std::string& word)
{
  if (word == "BYTE")
    return kByte;
  if (word == "CARD")
    return kCard;
  if (word == "INT")
    return kInt;
  return kChar;
}

void add_note(std::vector<ActionNote>& notes, int line, const char* message)
{
  ActionNote note;
  note.line = line;
  note.message = message;
  notes.push_back(std::move(note));
}

std::vector<std::string> words_of(const std::string& line)
{
  std::vector<std::string> words;
  bool quote = false;
  for (std::size_t i = 0; i < line.size();) {
    const unsigned char ch = static_cast<unsigned char>(line[i]);
    if (quote) {
      if (line[i] == '"') {
        if (i + 1 < line.size() && line[i + 1] == '"')
          i += 2;
        else {
          quote = false;
          ++i;
        }
      } else {
        ++i;
      }
      continue;
    }
    if (line[i] == '"') {
      quote = true;
      ++i;
      continue;
    }
    if (line[i] == ';')
      break;
    if (line[i] == '\'') {
      ++i;
      if (i < line.size())
        ++i;
      if (i < line.size() && line[i] == '\'')
        ++i;
      continue;
    }
    if (is_letter(ch)) {
      const std::size_t begin = i++;
      while (i < line.size() && is_ident(static_cast<unsigned char>(line[i])))
        ++i;
      words.push_back(upper_copy(line.substr(begin, i - begin)));
      continue;
    }
    ++i;
  }
  return words;
}

bool top_is_if(const std::vector<OpenBlock>& open)
{
  return !open.empty() && open.back().is_if;
}

void flush_pending(Pending& pending, int line, std::vector<ActionNote>& notes)
{
  if (pending == Pending::If)
    add_note(notes, line, kIfThen);
  else if (pending == Pending::ElseIf)
    add_note(notes, line, kElseIfThen);
  pending = Pending::None;
}

void check_type(const std::vector<std::string>& words, std::size_t i, int line,
                std::vector<ActionNote>& notes)
{
  std::size_t n = i + 1;
  if (n < words.size() && (words[n] == "ARRAY" || words[n] == "POINTER"))
    ++n;
  if (n < words.size() && words[n] == "FUNC")
    return;
  if (n >= words.size() || !is_name(words[n]))
    add_note(notes, line, type_message(words[i]));
}

void check_words(const std::vector<std::string>& words, int line, std::vector<OpenBlock>& open,
                 std::vector<ActionNote>& notes)
{
  Pending pending = Pending::None;
  for (std::size_t i = 0; i < words.size(); ++i) {
    const std::string& word = words[i];
    if (word == "IF") {
      flush_pending(pending, line, notes);
      OpenBlock block;
      block.is_if = true;
      block.line = line;
      open.push_back(block);
      pending = Pending::If;
    } else if (word == "ELSEIF") {
      flush_pending(pending, line, notes);
      if (!top_is_if(open))
        add_note(notes, line, kElseIf);
      pending = Pending::ElseIf;
    } else if (word == "ELSE") {
      flush_pending(pending, line, notes);
      if (!top_is_if(open))
        add_note(notes, line, kElse);
    } else if (word == "THEN") {
      pending = Pending::None;
    } else if (word == "FI") {
      flush_pending(pending, line, notes);
      if (top_is_if(open))
        open.pop_back();
      else
        add_note(notes, line, kFi);
    } else if (word == "DO") {
      flush_pending(pending, line, notes);
      OpenBlock block;
      block.is_if = false;
      block.line = line;
      open.push_back(block);
    } else if (word == "OD") {
      flush_pending(pending, line, notes);
      if (!open.empty() && !open.back().is_if)
        open.pop_back();
      else
        add_note(notes, line, kOd);
    } else if (word == "PROC") {
      if (i + 1 >= words.size() || !is_name(words[i + 1]))
        add_note(notes, line, kProc);
    } else if (word == "FUNC") {
      if (i + 1 >= words.size() || !is_name(words[i + 1]))
        add_note(notes, line, kFunc);
    } else if (is_type(word)) {
      check_type(words, i, line, notes);
    }
  }
  flush_pending(pending, line, notes);
}

void paint_range(std::vector<unsigned char>& styles, std::size_t begin, std::size_t end,
                 unsigned char style)
{
  for (std::size_t i = begin; i < end && i < styles.size(); ++i)
    styles[i] = style;
}

bool paints(const std::string& word, unsigned char& style)
{
  if (is_directive(word)) {
    style = kStylePreprocessor;
    return true;
  }
  if (is_reserved(word) || is_library(word)) {
    style = kStyleKeyword;
    return true;
  }
  return false;
}

}  // namespace

std::vector<ActionNote> check_action(const std::string& text)
{
  std::vector<ActionNote> notes;
  std::vector<OpenBlock> open;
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
    if (!trailing && !line.empty())
      check_words(words_of(line), editor_line, open, notes);
    if (stop == text.size())
      break;
    start = stop + 1;
    ++editor_line;
  }
  for (const OpenBlock& block : open)
    add_note(notes, block.line, block.is_if ? kIfOpen : kDoOpen);
  return notes;
}

std::vector<unsigned char> highlight_action(const std::string& text)
{
  std::vector<unsigned char> styles(text.size(), kStyleDefault);
  bool quote = false;
  for (std::size_t i = 0; i < text.size();) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (ch == '\n') {
      quote = false;
      ++i;
      continue;
    }
    if (quote) {
      styles[i] = kStyleString;
      if (text[i] == '"') {
        if (i + 1 < text.size() && text[i + 1] == '"') {
          styles[i + 1] = kStyleString;
          i += 2;
          continue;
        }
        quote = false;
      }
      ++i;
      continue;
    }
    if (text[i] == ';') {
      while (i < text.size() && text[i] != '\n') {
        styles[i] = kStyleComment;
        ++i;
      }
      continue;
    }
    if (text[i] == '"') {
      styles[i] = kStyleString;
      quote = true;
      ++i;
      continue;
    }
    if (text[i] == '\'') {
      const std::size_t begin = i++;
      if (i < text.size() && text[i] != '\n')
        ++i;
      if (i < text.size() && text[i] == '\'' && text[i] != '\n')
        ++i;
      paint_range(styles, begin, i, kStyleString);
      continue;
    }
    if (text[i] == '$') {
      const std::size_t begin = i++;
      while (i < text.size()) {
        const unsigned char hex = static_cast<unsigned char>(text[i]);
        const bool digit = is_digit(hex);
        const bool letter = (hex >= 'A' && hex <= 'F') || (hex >= 'a' && hex <= 'f');
        if (!digit && !letter)
          break;
        ++i;
      }
      paint_range(styles, begin, i, kStyleNumber);
      continue;
    }
    if (is_digit(ch)) {
      const std::size_t begin = i++;
      while (i < text.size() && is_digit(static_cast<unsigned char>(text[i])))
        ++i;
      paint_range(styles, begin, i, kStyleNumber);
      continue;
    }
    if (is_letter(ch)) {
      const std::size_t begin = i++;
      while (i < text.size() && is_ident(static_cast<unsigned char>(text[i])))
        ++i;
      unsigned char style = kStyleDefault;
      if (paints(upper_copy(text.substr(begin, i - begin)), style))
        paint_range(styles, begin, i, style);
      continue;
    }
    ++i;
  }
  return styles;
}

}  // namespace codeit
