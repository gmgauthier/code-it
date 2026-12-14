/* SPDX-License-Identifier: Unlicense */

#include "atari_basic.hpp"

#include "highlight.hpp"

#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

namespace codeit {
namespace {

struct Spell {
  const char* text;
  const char* means;
};

/* Appendix A statements. The period is part of an abbreviation. */
const Spell kStatements[] = {
    {"BYE", "BYE"},
    {"B.", "BYE"},
    {"CLOAD", "CLOAD"},
    {"CLOA.", "CLOAD"},
    {"CLOSE", "CLOSE"},
    {"CL.", "CLOSE"},
    {"CLR", "CLR"},
    {"COLOR", "COLOR"},
    {"COM", "COM"},
    {"CONT", "CONT"},
    {"CON.", "CONT"},
    {"CSAVE", "CSAVE"},
    {"DATA", "DATA"},
    {"D.", "DATA"},
    {"DEG", "DEG"},
    {"DE.", "DEG"},
    {"DIM", "DIM"},
    {"DI.", "DIM"},
    {"DOS", "DOS"},
    {"DO.", "DOS"},
    {"DRAWTO", "DRAWTO"},
    {"DR.", "DRAWTO"},
    {"END", "END"},
    {"ENTER", "ENTER"},
    {"FOR", "FOR"},
    {"GET", "GET"},
    {"GE.", "GET"},
    {"GOSUB", "GOSUB"},
    {"GOS.", "GOSUB"},
    {"GOTO", "GOTO"},
    {"G.", "GOTO"},
    {"GRAPHICS", "GRAPHICS"},
    {"GR.", "GRAPHICS"},
    {"IF", "IF"},
    {"INPUT", "INPUT"},
    {"LET", "LET"},
    {"LE.", "LET"},
    {"LIST", "LIST"},
    {"L.", "LIST"},
    {"LOAD", "LOAD"},
    {"LO.", "LOAD"},
    {"LOCATE", "LOCATE"},
    {"LOC.", "LOCATE"},
    {"LPRINT", "LPRINT"},
    {"LP.", "LPRINT"},
    {"NEW", "NEW"},
    {"NEXT", "NEXT"},
    {"N.", "NEXT"},
    {"NOTE", "NOTE"},
    {"NO.", "NOTE"},
    {"ON", "ON"},
    {"OPEN", "OPEN"},
    {"PLOT", "PLOT"},
    {"PL.", "PLOT"},
    {"POINT", "POINT"},
    {"P.", "POINT"},
    {"POKE", "POKE"},
    {"POK.", "POKE"},
    {"POP", "POP"},
    {"POSITION", "POSITION"},
    {"POS.", "POSITION"},
    {"PRINT", "PRINT"},
    {"PR.", "PRINT"},
    {"PUT", "PUT"},
    {"PU.", "PUT"},
    {"RAD", "RAD"},
    {"READ", "READ"},
    {"REA.", "READ"},
    {"REM", "REM"},
    {"R.", "REM"},
    {"RESTORE", "RESTORE"},
    {"RES.", "RESTORE"},
    {"RETURN", "RETURN"},
    {"RET.", "RETURN"},
    {"RUN", "RUN"},
    {"RU.", "RUN"},
    {"SAVE", "SAVE"},
    {"S.", "SAVE"},
    {"SETCOLOR", "SETCOLOR"},
    {"SE.", "SETCOLOR"},
    {"SOUND", "SOUND"},
    {"SO.", "SOUND"},
    {"STATUS", "STATUS"},
    {"ST.", "STATUS"},
    {"STOP", "STOP"},
    {"STO.", "STOP"},
    {"TRAP", "TRAP"},
    {"XIO", "XIO"},
};

const Spell kFunctions[] = {
    {"ABS", "ABS"},       {"ADR", "ADR"},     {"ASC", "ASC"},     {"ATN", "ATN"},
    {"CHR$", "CHR$"},     {"CLOG", "CLOG"},   {"COS", "COS"},     {"EXP", "EXP"},
    {"FRE", "FRE"},       {"INT", "INT"},     {"LEN", "LEN"},     {"LOG", "LOG"},
    {"PADDLE", "PADDLE"}, {"PEEK", "PEEK"},   {"PTRIG", "PTRIG"}, {"RND", "RND"},
    {"SGN", "SGN"},       {"SIN", "SIN"},     {"SQR", "SQR"},     {"STICK", "STICK"},
    {"STR$", "STR$"},     {"STRIG", "STRIG"}, {"USR", "USR"},     {"VAL", "VAL"},
};

const Spell kGlue[] = {
    {"AND", "AND"}, {"OR", "OR"}, {"NOT", "NOT"}, {"TO", "TO"}, {"STEP", "STEP"}, {"THEN", "THEN"},
};

enum class Kind { None, Statement, Function, Glue };

bool is_letter(unsigned char c)
{
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool is_digit(unsigned char c)
{
  return c >= '0' && c <= '9';
}

bool is_space(unsigned char c)
{
  return c == ' ' || c == '\t';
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

const Spell* find_spell(const Spell* table, std::size_t count, const std::string& word)
{
  for (std::size_t i = 0; i < count; ++i) {
    if (word == table[i].text)
      return &table[i];
  }
  return nullptr;
}

Kind lookup(const std::string& word, const char*& means)
{
  if (const Spell* spell =
          find_spell(kStatements, sizeof kStatements / sizeof kStatements[0], word)) {
    means = spell->means;
    return Kind::Statement;
  }
  if (const Spell* spell = find_spell(kFunctions, sizeof kFunctions / sizeof kFunctions[0], word)) {
    means = spell->means;
    return Kind::Function;
  }
  if (const Spell* spell = find_spell(kGlue, sizeof kGlue / sizeof kGlue[0], word)) {
    means = spell->means;
    return Kind::Glue;
  }
  means = nullptr;
  return Kind::None;
}

bool is_means(const char* means, const char* word)
{
  return means != nullptr && std::strcmp(means, word) == 0;
}

void skip_space(const std::string& text, std::size_t& i, std::size_t end)
{
  while (i < end && is_space(static_cast<unsigned char>(text[i])))
    ++i;
}

std::string read_word(const std::string& text, std::size_t& i, std::size_t end)
{
  if (i >= end || !is_letter(static_cast<unsigned char>(text[i])))
    return {};
  const std::size_t begin = i++;
  while (i < end && (is_letter(static_cast<unsigned char>(text[i])) ||
                     is_digit(static_cast<unsigned char>(text[i]))))
    ++i;
  if (i < end && text[i] == '$')
    ++i;
  return upper_copy(text.substr(begin, i - begin));
}

bool read_number(const std::string& text, std::size_t& i, std::size_t end, int& out)
{
  skip_space(text, i, end);
  if (i >= end || !is_digit(static_cast<unsigned char>(text[i])))
    return false;
  int value = 0;
  while (i < end && is_digit(static_cast<unsigned char>(text[i]))) {
    const int digit = text[i] - '0';
    if (value > (32767 - digit) / 10)
      return false;
    value = value * 10 + digit;
    ++i;
  }
  out = value;
  return true;
}

std::size_t statement_end(const std::string& text, std::size_t begin, std::size_t end)
{
  bool quote = false;
  for (std::size_t i = begin; i < end; ++i) {
    if (quote) {
      if (text[i] == '"') {
        if (i + 1 < end && text[i + 1] == '"')
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (text[i] == '"')
      quote = true;
    else if (text[i] == ':')
      return i;
  }
  return end;
}

bool balanced(const std::string& text, std::size_t begin, std::size_t end)
{
  bool quote = false;
  int paren = 0;
  for (std::size_t i = begin; i < end; ++i) {
    if (quote) {
      if (text[i] == '"') {
        if (i + 1 < end && text[i + 1] == '"')
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (text[i] == '"')
      quote = true;
    else if (text[i] == '(')
      ++paren;
    else if (text[i] == ')') {
      if (paren == 0)
        return false;
      --paren;
    }
  }
  return !quote && paren == 0;
}

bool find_word(const std::string& text, std::size_t begin, std::size_t end, const char* word,
               std::size_t& at)
{
  bool quote = false;
  std::size_t i = begin;
  while (i < end) {
    if (quote) {
      if (text[i] == '"') {
        if (i + 1 < end && text[i + 1] == '"')
          ++i;
        else
          quote = false;
      }
      ++i;
      continue;
    }
    if (text[i] == '"') {
      quote = true;
      ++i;
      continue;
    }
    if (is_letter(static_cast<unsigned char>(text[i]))) {
      const std::size_t word_at = i;
      const std::string got = read_word(text, i, end);
      if (got == word) {
        at = word_at;
        return true;
      }
      continue;
    }
    ++i;
  }
  return false;
}

bool has_equals(const std::string& text, std::size_t begin, std::size_t end)
{
  bool quote = false;
  for (std::size_t i = begin; i < end; ++i) {
    if (quote) {
      if (text[i] == '"') {
        if (i + 1 < end && text[i + 1] == '"')
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (text[i] == '"')
      quote = true;
    else if (text[i] == '=')
      return true;
  }
  return false;
}

struct OpenFor {
  int line = 0;
  std::string name;
};

struct Jump {
  int line = 0;
  int target = 0;
};

struct Head {
  Kind kind = Kind::None;
  const char* means = nullptr;
  std::size_t after = 0;
  bool remark = false;
};

Head read_head(const std::string& text, std::size_t i, std::size_t end)
{
  Head head;
  head.after = i;
  if (i >= end)
    return head;
  if (text[i] == '?') {
    head.kind = Kind::Statement;
    head.means = "PRINT";
    head.after = i + 1;
    return head;
  }
  if (text[i] == '.') {
    head.kind = Kind::Statement;
    head.means = "REM";
    head.remark = true;
    head.after = end;
    return head;
  }
  const std::string word = read_word(text, i, end);
  if (word.empty())
    return head;
  if (i < end && text[i] == '.') {
    ++i;
    const char* means = nullptr;
    const Kind kind = lookup(word + ".", means);
    head.kind = kind;
    head.means = means;
    head.after = i;
    head.remark = is_means(means, "REM");
    return head;
  }
  if (word == "GO") {
    std::size_t next = i;
    skip_space(text, next, end);
    std::size_t to_at = next;
    const std::string second = read_word(text, to_at, end);
    if (second == "TO") {
      head.kind = Kind::Statement;
      head.means = "GOTO";
      head.after = to_at;
      return head;
    }
  }
  const char* means = nullptr;
  head.kind = lookup(word, means);
  head.means = means;
  head.after = i;
  head.remark = is_means(means, "REM");
  return head;
}

bool name_ok(const std::string& name)
{
  if (name.empty() || !is_letter(static_cast<unsigned char>(name[0])))
    return false;
  const char* means = nullptr;
  return lookup(name, means) == Kind::None;
}

void add_note(std::vector<BasicNote>& notes, int line, const char* message)
{
  BasicNote note;
  note.line = line;
  note.message = message;
  notes.push_back(std::move(note));
}

}  // namespace

std::vector<BasicNote> check_atari_basic(const std::string& text)
{
  std::vector<BasicNote> notes;
  std::vector<OpenFor> loops;
  std::vector<Jump> jumps;
  std::unordered_set<int> lines;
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
      if (static_cast<int>(line.size()) > kAtariLineMax)
        add_note(notes, editor_line, "That line is too long.");
      std::size_t i = 0;
      skip_space(line, i, line.size());
      int number = 0;
      const std::size_t number_at = i;
      if (!read_number(line, i, line.size(), number)) {
        if (number_at < line.size())
          add_note(notes, editor_line, "Broken statement.");
      } else {
        lines.insert(number);
        const std::size_t end = line.size();
        while (i < end) {
          skip_space(line, i, end);
          if (i >= end)
            break;
          if (line[i] == ':') {
            add_note(notes, editor_line, "Broken statement.");
            ++i;
            continue;
          }
          const Head head = read_head(line, i, end);
          if (head.remark) {
            i = end;
            break;
          }
          const std::size_t stmt_end = statement_end(line, i, end);
          if (head.kind == Kind::None && head.after == i) {
            add_note(notes, editor_line, "Broken statement.");
          } else if (!balanced(line, i, stmt_end)) {
            add_note(notes, editor_line, "Broken statement.");
          } else if (head.kind == Kind::Function || head.kind == Kind::Glue) {
            add_note(notes, editor_line, "Broken statement.");
          } else if (head.kind == Kind::None) {
            const std::string word = upper_copy(line.substr(i, head.after - i));
            if (name_ok(word) && has_equals(line, head.after, stmt_end)) {
              /* Implied LET. */
            } else {
              add_note(notes, editor_line, "Unknown keyword.");
            }
          } else if (is_means(head.means, "FOR")) {
            std::size_t at = head.after;
            skip_space(line, at, stmt_end);
            const std::string name = read_word(line, at, stmt_end);
            skip_space(line, at, stmt_end);
            std::size_t to_at = 0;
            if (!name_ok(name) || at >= stmt_end || line[at] != '=' ||
                !find_word(line, at + 1, stmt_end, "TO", to_at)) {
              add_note(notes, editor_line, "Broken statement.");
            } else {
              OpenFor loop;
              loop.line = editor_line;
              loop.name = name;
              loops.push_back(std::move(loop));
            }
          } else if (is_means(head.means, "NEXT")) {
            std::size_t at = head.after;
            skip_space(line, at, stmt_end);
            const std::string name = read_word(line, at, stmt_end);
            if (!name_ok(name) || loops.empty() || loops.back().name != name)
              add_note(notes, editor_line, "Broken statement.");
            else
              loops.pop_back();
          } else if (is_means(head.means, "GOTO") || is_means(head.means, "GOSUB") ||
                     is_means(head.means, "TRAP")) {
            std::size_t at = head.after;
            int target = 0;
            if (!read_number(line, at, stmt_end, target))
              add_note(notes, editor_line, "Broken statement.");
            else
              jumps.push_back(Jump{editor_line, target});
          } else if (is_means(head.means, "IF")) {
            std::size_t then_at = 0;
            if (!find_word(line, head.after, stmt_end, "THEN", then_at)) {
              add_note(notes, editor_line, "Broken statement.");
            } else {
              std::size_t at = then_at + 4;
              skip_space(line, at, stmt_end);
              if (at < stmt_end && is_digit(static_cast<unsigned char>(line[at]))) {
                int target = 0;
                if (!read_number(line, at, stmt_end, target))
                  add_note(notes, editor_line, "Broken statement.");
                else
                  jumps.push_back(Jump{editor_line, target});
              }
            }
          } else if (is_means(head.means, "ON")) {
            std::size_t goto_at = 0;
            std::size_t gosub_at = 0;
            const bool has_goto = find_word(line, head.after, stmt_end, "GOTO", goto_at);
            const bool has_gosub = find_word(line, head.after, stmt_end, "GOSUB", gosub_at);
            if (!has_goto && !has_gosub) {
              add_note(notes, editor_line, "Broken statement.");
            } else {
              const bool use_gosub = has_gosub && (!has_goto || gosub_at < goto_at);
              const std::size_t word_at = use_gosub ? gosub_at : goto_at;
              std::size_t at = word_at + (use_gosub ? 5 : 4);
              bool any = false;
              while (at < stmt_end) {
                int target = 0;
                if (!read_number(line, at, stmt_end, target))
                  break;
                jumps.push_back(Jump{editor_line, target});
                any = true;
                skip_space(line, at, stmt_end);
                if (at < stmt_end && line[at] == ',') {
                  ++at;
                  continue;
                }
                break;
              }
              if (!any)
                add_note(notes, editor_line, "Broken statement.");
            }
          }
          i = stmt_end;
          if (i < end && line[i] == ':')
            ++i;
        }
      }
    }
    if (stop == text.size())
      break;
    start = stop + 1;
    ++editor_line;
  }
  for (const OpenFor& loop : loops)
    add_note(notes, loop.line, "FOR without NEXT.");
  for (const Jump& jump : jumps) {
    if (lines.find(jump.target) == lines.end())
      add_note(notes, jump.line, "No such line.");
  }
  return notes;
}

std::vector<unsigned char> highlight_atari_basic(const std::string& text)
{
  const std::size_t n = text.size();
  std::vector<unsigned char> styles(n, kStyleDefault);
  bool quote = false;
  bool comment = false;
  bool stmt = true;
  std::size_t i = 0;
  while (i < n) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (ch == '\n') {
      quote = false;
      comment = false;
      stmt = true;
      ++i;
      continue;
    }
    if (comment) {
      styles[i] = kStyleComment;
      ++i;
      continue;
    }
    if (quote) {
      styles[i] = kStyleString;
      if (ch == '"') {
        if (i + 1 < n && text[i + 1] == '"') {
          styles[i + 1] = kStyleString;
          ++i;
        } else {
          quote = false;
        }
      }
      ++i;
      continue;
    }
    if (ch == '"') {
      styles[i] = kStyleString;
      quote = true;
      stmt = false;
      ++i;
      continue;
    }
    if (stmt && ch == '.') {
      comment = true;
      styles[i] = kStyleComment;
      ++i;
      continue;
    }
    if (ch == '?') {
      styles[i] = kStyleKeyword;
      stmt = false;
      ++i;
      continue;
    }
    if (is_digit(ch)) {
      while (i < n && is_digit(static_cast<unsigned char>(text[i]))) {
        styles[i] = kStyleNumber;
        ++i;
      }
      stmt = false;
      continue;
    }
    if (is_letter(ch)) {
      const std::size_t begin = i;
      std::size_t cursor = i;
      const std::string word = read_word(text, cursor, n);
      std::string key = word;
      if (cursor < n && text[cursor] == '.') {
        key.push_back('.');
        ++cursor;
      }
      const char* means = nullptr;
      const Kind kind = lookup(key, means);
      const bool remark = is_means(means, "REM");
      if (kind != Kind::None) {
        for (std::size_t at = begin; at < cursor; ++at)
          styles[at] = kStyleKeyword;
      }
      if (remark) {
        comment = true;
        for (std::size_t at = begin; at < cursor && at < n; ++at)
          styles[at] = kStyleComment;
      }
      i = cursor;
      stmt = false;
      continue;
    }
    if (ch == ':')
      stmt = true;
    else if (!is_space(ch))
      stmt = false;
    ++i;
  }
  return styles;
}

}  // namespace codeit
