/* SPDX-License-Identifier: Unlicense */

#include "basic.hpp"

#include "highlight.hpp"

#include <cstring>
#include <iterator>
#include <string>
#include <unordered_set>
#include <vector>

namespace codeit {
namespace {

const char* kUnknown = "Unknown keyword.";
const char* kBroken = "Broken statement.";
const char* kFor = "FOR without NEXT.";
const char* kNoLine = "No such line.";
const char* kLong = "That line is too long.";

const char* kCbm2Statements[] = {
    "CLOSE",   "CLR",    "CMD",  "CONT", "DATA",  "DEF",    "DIM",    "END",  "FOR",
    "GET",     "GOSUB",  "GOTO", "IF",   "INPUT", "INPUT#", "LET",    "LIST", "LOAD",
    "NEW",     "NEXT",   "ON",   "OPEN", "POKE",  "PRINT",  "PRINT#", "READ", "REM",
    "RESTORE", "RETURN", "RUN",  "SAVE", "STOP",  "SYS",    "VERIFY", "WAIT",
};

const char* kCbm2Functions[] = {
    "ABS",   "ASC", "ATN", "CHR$", "COS",  "EXP", "FN",     "FRE", "INT",
    "LEFT$", "LEN", "LOG", "MID$", "PEEK", "POS", "RIGHT$", "RND", "SGN",
    "SIN",   "SPC", "SQR", "STR$", "TAB",  "TAN", "USR",    "VAL",
};

const char* kCbm2Glue[] = {"AND", "OR", "NOT", "TO", "STEP", "THEN"};

const char* kCbm35Statements[] = {
    "CLOSE",    "CLR",    "CMD",   "CONT",   "DATA",    "DEF",     "DIM",    "END",     "FOR",
    "GET",      "GOSUB",  "GOTO",  "IF",     "INPUT",   "INPUT#",  "LET",    "LIST",    "LOAD",
    "NEW",      "NEXT",   "ON",    "OPEN",   "POKE",    "PRINT",   "PRINT#", "READ",    "REM",
    "RESTORE",  "RETURN", "RUN",   "SAVE",   "STOP",    "SYS",     "VERIFY", "WAIT",    "AUTO",
    "BACKUP",   "BOX",    "CHAR",  "CIRCLE", "COLLECT", "COLOR",   "COPY",   "DELETE",  "DIRECTORY",
    "DISPOSE",  "DLOAD",  "DO",    "DRAW",   "DSAVE",   "ELSE",    "EXIT",   "GRAPHIC", "GSHAPE",
    "HEADER",   "HELP",   "KEY",   "LOCATE", "LOOP",    "MONITOR", "PAINT",  "PUDEF",   "RENAME",
    "RENUMBER", "RESUME", "SCALE", "SCNCLR", "SCRATCH", "SSHAPE",  "TRAP",   "USING",   "VOL",
};

const char* kCbm35Functions[] = {
    "ABS",  "ASC",  "ATN", "CHR$",   "COS",  "EXP",   "FN",  "FRE",  "INT",  "LEFT$", "LEN",  "LOG",
    "MID$", "PEEK", "POS", "RIGHT$", "RND",  "SGN",   "SIN", "SPC",  "SQR",  "STR$",  "TAB",  "TAN",
    "USR",  "VAL",  "DEC", "ERR$",   "HEX$", "INSTR", "JOY", "RCLR", "RDOT", "RGR",   "RLUM",
};

const char* kCbm35Glue[] = {"AND", "OR", "NOT", "TO", "STEP", "THEN", "WHILE", "UNTIL"};

const char* kCbm7Statements[] = {
    "BANK",    "BOOT",     "BLOAD",  "BSAVE", "COLLISION", "CONCAT", "DCLEAR",   "DCLOSE", "DOPEN",
    "DVERIFY", "ENVELOPE", "FAST",   "FETCH", "FILTER",    "GO64",   "MOVSPR",   "PLAY",   "RECORD",
    "RREG",    "RSPCOLOR", "RSPPOS", "SLEEP", "SLOW",      "SOUND",  "SPRCOLOR", "SPRDEF", "SPRITE",
    "SPRSAV",  "STASH",    "SWAP",   "TEMPO", "WIDTH",     "WINDOW",
};

const char* kCbm7Functions[] = {"BUMP", "PEN", "POINTER", "POT", "RSPRITE"};

const char* kCbm7Glue[] = {"XOR"};

const char* kApsStatements[] = {
    "CALL",    "CLEAR",   "COLOR=", "CONT",   "DATA",   "DEF",  "DEL",   "DIM",     "DRAW",
    "END",     "FLASH",   "FOR",    "GET",    "GOSUB",  "GOTO", "GR",    "HCOLOR=", "HGR",
    "HGR2",    "HIMEM:",  "HLIN",   "HOME",   "HPLOT",  "HTAB", "IF",    "IN#",     "INPUT",
    "INVERSE", "LET",     "LIST",   "LOAD",   "LOMEM:", "NEW",  "NEXT",  "NORMAL",  "NOTRACE",
    "ON",      "ONERR",   "PLOT",   "POKE",   "POP",    "PR#",  "PRINT", "READ",    "RECALL",
    "REM",     "RESTORE", "RESUME", "RETURN", "ROT=",   "RUN",  "SAVE",  "SCALE=",  "SHLOAD",
    "SPEED=",  "STOP",    "STORE",  "TEXT",   "TRACE",  "VLIN", "VTAB",  "WAIT",    "XDRAW",
};

const char* kApsFunctions[] = {
    "ABS", "ASC", "ATN",  "CHR$", "COS",  "EXP", "FN",     "FRE", "INT",  "LEFT$",
    "LEN", "LOG", "MID$", "PDL",  "PEEK", "POS", "RIGHT$", "RND", "SCRN", "SGN",
    "SIN", "SPC", "SQR",  "STR$", "TAB",  "TAN", "USR",    "VAL",
};

const char* kApsGlue[] = {"AND", "OR", "NOT", "TO", "STEP", "THEN", "AT"};

const char* kTbxStatements[] = {
    "BYE",      "CLOAD",    "CLOSE", "CLR",    "COLOR", "COM",     "CONT",    "CSAVE",  "DATA",
    "DEG",      "DIM",      "DOS",   "DRAWTO", "END",   "ENTER",   "FOR",     "GET",    "GOSUB",
    "GOTO",     "GRAPHICS", "IF",    "INPUT",  "LET",   "LIST",    "LOAD",    "LOCATE", "LPRINT",
    "NEW",      "NEXT",     "NOTE",  "ON",     "OPEN",  "PLOT",    "POINT",   "POKE",   "POP",
    "POSITION", "PRINT",    "PUT",   "RAD",    "READ",  "REM",     "RESTORE", "RETURN", "RUN",
    "SAVE",     "SETCOLOR", "SOUND", "STATUS", "STOP",  "TRAP",    "XIO",     "ELSE",   "ENDIF",
    "WHILE",    "WEND",     "DO",    "LOOP",   "PROC",  "ENDPROC", "REPEAT",  "UNTIL",
};

const char* kTbxFunctions[] = {
    "ABS",    "ADR",  "ASC",   "ATN", "CHR$", "CLOG", "COS", "EXP",   "FRE",  "INT",   "LEN", "LOG",
    "PADDLE", "PEEK", "PTRIG", "RND", "SGN",  "SIN",  "SQR", "STICK", "STR$", "STRIG", "USR", "VAL",
};

const char* kTbxGlue[] = {"AND", "OR", "NOT", "TO", "STEP", "THEN"};

struct Abbrev {
  const char* text;
  const char* means;
};

const Abbrev kTbxAbbrevs[] = {
    {"B.", "BYE"},       {"CLOA.", "CLOAD"}, {"CL.", "CLOSE"},  {"CON.", "CONT"},
    {"D.", "DATA"},      {"DE.", "DEG"},     {"DI.", "DIM"},    {"DO.", "DOS"},
    {"DR.", "DRAWTO"},   {"GE.", "GET"},     {"GOS.", "GOSUB"}, {"G.", "GOTO"},
    {"GR.", "GRAPHICS"}, {"LE.", "LET"},     {"L.", "LIST"},    {"LO.", "LOAD"},
    {"LOC.", "LOCATE"},  {"LP.", "LPRINT"},  {"N.", "NEXT"},    {"NO.", "NOTE"},
    {"PL.", "PLOT"},     {"P.", "POINT"},    {"POK.", "POKE"},  {"POS.", "POSITION"},
    {"PR.", "PRINT"},    {"PU.", "PUT"},     {"REA.", "READ"},  {"R.", "REM"},
    {"RES.", "RESTORE"}, {"RET.", "RETURN"}, {"RU.", "RUN"},    {"S.", "SAVE"},
    {"SE.", "SETCOLOR"}, {"SO.", "SOUND"},   {"ST.", "STATUS"}, {"STO.", "STOP"},
};

enum class Kind { None, Statement, Function, Glue };

struct Table {
  const char* const* statements;
  int statement_count;
  const char* const* functions;
  int function_count;
  const char* const* glue;
  int glue_count;
  const Abbrev* abbrevs;
  int abbrev_count;
  int line_max;
  bool question;
  bool letter_abbrev;
  bool ampersand;
  bool period;
};

int count_of(const char* const* begin, const char* const* end)
{
  return static_cast<int>(end - begin);
}

Table make_table(const char* const* statements, int statement_count, const char* const* functions,
                 int function_count, const char* const* glue, int glue_count, int line_max,
                 bool question, bool letter_abbrev, bool ampersand)
{
  Table table{};
  table.statements = statements;
  table.statement_count = statement_count;
  table.functions = functions;
  table.function_count = function_count;
  table.glue = glue;
  table.glue_count = glue_count;
  table.line_max = line_max;
  table.question = question;
  table.letter_abbrev = letter_abbrev;
  table.ampersand = ampersand;
  return table;
}

Table cbm7_table()
{
  static std::vector<const char*> statements;
  static std::vector<const char*> functions;
  static std::vector<const char*> glue;
  if (statements.empty()) {
    statements.insert(statements.end(), std::begin(kCbm35Statements), std::end(kCbm35Statements));
    statements.insert(statements.end(), std::begin(kCbm7Statements), std::end(kCbm7Statements));
    functions.insert(functions.end(), std::begin(kCbm35Functions), std::end(kCbm35Functions));
    functions.insert(functions.end(), std::begin(kCbm7Functions), std::end(kCbm7Functions));
    glue.insert(glue.end(), std::begin(kCbm35Glue), std::end(kCbm35Glue));
    glue.insert(glue.end(), std::begin(kCbm7Glue), std::end(kCbm7Glue));
  }
  return make_table(statements.data(), static_cast<int>(statements.size()), functions.data(),
                    static_cast<int>(functions.size()), glue.data(), static_cast<int>(glue.size()),
                    80, true, true, false);
}

Table table_for(BasicDialect dialect)
{
  if (dialect == BasicDialect::Applesoft) {
    return make_table(kApsStatements,
                      count_of(std::begin(kApsStatements), std::end(kApsStatements)), kApsFunctions,
                      count_of(std::begin(kApsFunctions), std::end(kApsFunctions)), kApsGlue,
                      count_of(std::begin(kApsGlue), std::end(kApsGlue)), 239, true, false, true);
  }
  if (dialect == BasicDialect::Cbm7)
    return cbm7_table();
  if (dialect == BasicDialect::Cbm35) {
    return make_table(
        kCbm35Statements, count_of(std::begin(kCbm35Statements), std::end(kCbm35Statements)),
        kCbm35Functions, count_of(std::begin(kCbm35Functions), std::end(kCbm35Functions)),
        kCbm35Glue, count_of(std::begin(kCbm35Glue), std::end(kCbm35Glue)), 80, true, true, false);
  }
  if (dialect == BasicDialect::Turbo) {
    Table table = make_table(
        kTbxStatements, count_of(std::begin(kTbxStatements), std::end(kTbxStatements)),
        kTbxFunctions, count_of(std::begin(kTbxFunctions), std::end(kTbxFunctions)), kTbxGlue,
        count_of(std::begin(kTbxGlue), std::end(kTbxGlue)), 120, true, false, false);
    table.period = true;
    table.abbrevs = kTbxAbbrevs;
    table.abbrev_count = static_cast<int>(sizeof kTbxAbbrevs / sizeof kTbxAbbrevs[0]);
    return table;
  }
  return make_table(
      kCbm2Statements, count_of(std::begin(kCbm2Statements), std::end(kCbm2Statements)),
      kCbm2Functions, count_of(std::begin(kCbm2Functions), std::end(kCbm2Functions)), kCbm2Glue,
      count_of(std::begin(kCbm2Glue), std::end(kCbm2Glue)), 80, true, true, false);
}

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

const char* unique_letter(const Table& table, char letter)
{
  const char* found = nullptr;
  for (int i = 0; i < table.statement_count; ++i) {
    if (table.statements[i][0] != letter)
      continue;
    if (found != nullptr)
      return nullptr;
    found = table.statements[i];
  }
  return found;
}

const char* find_word_text(const char* const* table, int count, const std::string& word)
{
  for (int i = 0; i < count; ++i) {
    if (word == table[i])
      return table[i];
  }
  return nullptr;
}

Kind lookup(const Table& table, const std::string& word, const char*& means)
{
  if (const char* found = find_word_text(table.statements, table.statement_count, word)) {
    means = found;
    return Kind::Statement;
  }
  if (table.letter_abbrev && word.size() == 1) {
    if (const char* full = unique_letter(table, word[0])) {
      means = full;
      return Kind::Statement;
    }
  }
  if (table.period) {
    for (int i = 0; i < table.abbrev_count; ++i) {
      if (word == table.abbrevs[i].text) {
        means = table.abbrevs[i].means;
        return Kind::Statement;
      }
    }
  }
  if (find_word_text(table.functions, table.function_count, word) != nullptr) {
    means = nullptr;
    return Kind::Function;
  }
  if (find_word_text(table.glue, table.glue_count, word) != nullptr) {
    means = nullptr;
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

std::string read_word(const Table& table, const std::string& text, std::size_t& i, std::size_t end)
{
  if (i >= end || !is_letter(static_cast<unsigned char>(text[i])))
    return {};
  const std::size_t begin = i++;
  while (i < end && (is_letter(static_cast<unsigned char>(text[i])) ||
                     is_digit(static_cast<unsigned char>(text[i]))))
    ++i;
  if (i < end && text[i] == '$')
    ++i;
  if (i < end && text[i] == '#')
    ++i;
  std::string word = upper_copy(text.substr(begin, i - begin));
  if (i < end && (text[i] == '=' || text[i] == ':')) {
    const std::string with = word + text[i];
    if (find_word_text(table.statements, table.statement_count, with) != nullptr) {
      ++i;
      word = with;
    }
  }
  return word;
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

bool colon_binds_keyword(const Table& table, const std::string& text, std::size_t colon)
{
  if (colon == 0)
    return false;
  std::size_t begin = colon;
  while (begin > 0) {
    const unsigned char c = static_cast<unsigned char>(text[begin - 1]);
    if (!is_letter(c) && !is_digit(c))
      break;
    --begin;
  }
  if (begin == colon)
    return false;
  const std::string word = upper_copy(text.substr(begin, colon - begin)) + ":";
  return find_word_text(table.statements, table.statement_count, word) != nullptr;
}

std::size_t statement_end(const Table& table, const std::string& text, std::size_t begin,
                          std::size_t end)
{
  bool quote = false;
  for (std::size_t i = begin; i < end; ++i) {
    if (quote) {
      if (text[i] == '"')
        quote = false;
      continue;
    }
    if (text[i] == '"')
      quote = true;
    else if (text[i] == ':' && !colon_binds_keyword(table, text, i))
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
      if (text[i] == '"')
        quote = false;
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

bool find_word(const Table& table, const std::string& text, std::size_t begin, std::size_t end,
               const char* word, std::size_t& at)
{
  bool quote = false;
  std::size_t i = begin;
  while (i < end) {
    if (quote) {
      if (text[i] == '"')
        quote = false;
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
      const std::string got = read_word(table, text, i, end);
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
      if (text[i] == '"')
        quote = false;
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

struct OpenBlock {
  int line = 0;
  const char* means = nullptr;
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

Head read_head(const Table& table, const std::string& text, std::size_t i, std::size_t end)
{
  Head head;
  head.after = i;
  if (i >= end)
    return head;
  if (table.question && text[i] == '?') {
    head.kind = Kind::Statement;
    head.means = "PRINT";
    head.after = i + 1;
    return head;
  }
  if (table.ampersand && text[i] == '&') {
    head.kind = Kind::Statement;
    head.means = "&";
    head.after = i + 1;
    return head;
  }
  if (table.period && text[i] == '.') {
    head.kind = Kind::Statement;
    head.means = "REM";
    head.remark = true;
    head.after = end;
    return head;
  }
  const std::string word = read_word(table, text, i, end);
  if (word.empty())
    return head;
  if (table.period && i < end && text[i] == '.') {
    ++i;
    const char* means = nullptr;
    head.kind = lookup(table, word + ".", means);
    head.means = means;
    head.after = i;
    head.remark = is_means(means, "REM");
    return head;
  }
  if (word == "GO") {
    std::size_t next = i;
    skip_space(text, next, end);
    std::size_t to_at = next;
    const std::string second = read_word(table, text, to_at, end);
    if (second == "TO") {
      head.kind = Kind::Statement;
      head.means = "GOTO";
      head.after = to_at;
      return head;
    }
  }
  const char* means = nullptr;
  head.kind = lookup(table, word, means);
  head.means = means;
  head.after = i;
  head.remark = is_means(means, "REM");
  return head;
}

bool name_ok(const Table& table, const std::string& name)
{
  if (name.empty() || !is_letter(static_cast<unsigned char>(name[0])))
    return false;
  const char* means = nullptr;
  return lookup(table, name, means) == Kind::None;
}

void add_note(std::vector<BasicNote>& notes, int line, const char* message)
{
  BasicNote note;
  note.line = line;
  note.message = message;
  notes.push_back(std::move(note));
}

}  // namespace

bool is_basic(Language language)
{
  return language == Language::Cbm2 || language == Language::Applesoft ||
         language == Language::TurboBasic || language == Language::Cbm35 ||
         language == Language::Cbm7;
}

BasicDialect basic_dialect(Language language)
{
  if (language == Language::Applesoft)
    return BasicDialect::Applesoft;
  if (language == Language::TurboBasic)
    return BasicDialect::Turbo;
  if (language == Language::Cbm35)
    return BasicDialect::Cbm35;
  if (language == Language::Cbm7)
    return BasicDialect::Cbm7;
  return BasicDialect::Cbm2;
}

std::vector<BasicNote> check_basic(const std::string& text, BasicDialect dialect)
{
  const Table table = table_for(dialect);
  std::vector<BasicNote> notes;
  std::vector<OpenFor> loops;
  std::vector<OpenBlock> blocks;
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
      if (static_cast<int>(line.size()) > table.line_max)
        add_note(notes, editor_line, kLong);
      std::size_t i = 0;
      skip_space(line, i, line.size());
      int number = 0;
      const std::size_t number_at = i;
      if (!read_number(line, i, line.size(), number)) {
        if (number_at < line.size())
          add_note(notes, editor_line, kBroken);
      } else {
        lines.insert(number);
        const std::size_t end = line.size();
        while (i < end) {
          skip_space(line, i, end);
          if (i >= end)
            break;
          if (line[i] == ':') {
            add_note(notes, editor_line, kBroken);
            ++i;
            continue;
          }
          const Head head = read_head(table, line, i, end);
          if (head.remark) {
            i = end;
            break;
          }
          const std::size_t stmt_end = statement_end(table, line, i, end);
          if (head.kind == Kind::None && head.after == i) {
            add_note(notes, editor_line, kBroken);
          } else if (!balanced(line, i, stmt_end)) {
            add_note(notes, editor_line, kBroken);
          } else if (head.kind == Kind::Function || head.kind == Kind::Glue) {
            add_note(notes, editor_line, kBroken);
          } else if (head.kind == Kind::None) {
            const std::string word = upper_copy(line.substr(i, head.after - i));
            if (!(name_ok(table, word) && has_equals(line, head.after, stmt_end)))
              add_note(notes, editor_line, kUnknown);
          } else if (is_means(head.means, "FOR")) {
            std::size_t at = head.after;
            skip_space(line, at, stmt_end);
            const std::string name = read_word(table, line, at, stmt_end);
            skip_space(line, at, stmt_end);
            std::size_t to_at = 0;
            if (!name_ok(table, name) || at >= stmt_end || line[at] != '=' ||
                !find_word(table, line, at + 1, stmt_end, "TO", to_at)) {
              add_note(notes, editor_line, kBroken);
            } else {
              OpenFor loop;
              loop.line = editor_line;
              loop.name = name;
              loops.push_back(std::move(loop));
            }
          } else if (is_means(head.means, "NEXT")) {
            std::size_t at = head.after;
            skip_space(line, at, stmt_end);
            const std::string name = read_word(table, line, at, stmt_end);
            if (!name_ok(table, name) || loops.empty() || loops.back().name != name)
              add_note(notes, editor_line, kBroken);
            else
              loops.pop_back();
          } else if (is_means(head.means, "GOTO") || is_means(head.means, "GOSUB")) {
            std::size_t at = head.after;
            int target = 0;
            if (!read_number(line, at, stmt_end, target))
              add_note(notes, editor_line, kBroken);
            else
              jumps.push_back(Jump{editor_line, target});
          } else if (is_means(head.means, "IF")) {
            std::size_t then_at = 0;
            if (!find_word(table, line, head.after, stmt_end, "THEN", then_at)) {
              add_note(notes, editor_line, kBroken);
            } else {
              std::size_t at = then_at + 4;
              skip_space(line, at, stmt_end);
              if (at < stmt_end && is_digit(static_cast<unsigned char>(line[at]))) {
                int target = 0;
                if (read_number(line, at, stmt_end, target))
                  jumps.push_back(Jump{editor_line, target});
              }
            }
          } else if ((is_means(head.means, "WHILE") &&
                      find_word_text(table.statements, table.statement_count, "WEND") != nullptr) ||
                     is_means(head.means, "DO") || is_means(head.means, "REPEAT") ||
                     is_means(head.means, "PROC")) {
            OpenBlock block;
            block.line = editor_line;
            block.means = head.means;
            blocks.push_back(block);
          } else if (is_means(head.means, "WEND") || is_means(head.means, "LOOP") ||
                     is_means(head.means, "UNTIL") || is_means(head.means, "ENDPROC")) {
            const char* opener = "WHILE";
            if (is_means(head.means, "LOOP"))
              opener = "DO";
            else if (is_means(head.means, "UNTIL"))
              opener = "REPEAT";
            else if (is_means(head.means, "ENDPROC"))
              opener = "PROC";
            if (blocks.empty() || !is_means(blocks.back().means, opener))
              add_note(notes, editor_line, kBroken);
            else
              blocks.pop_back();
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
    add_note(notes, loop.line, kFor);
  for (const OpenBlock& block : blocks)
    add_note(notes, block.line, kBroken);
  for (const Jump& jump : jumps) {
    if (lines.find(jump.target) == lines.end())
      add_note(notes, jump.line, kNoLine);
  }
  return notes;
}

std::vector<unsigned char> highlight_basic(const std::string& text, BasicDialect dialect)
{
  const Table table = table_for(dialect);
  const std::size_t n = text.size();
  std::vector<unsigned char> styles(n, kStyleDefault);
  bool quote = false;
  bool comment = false;
  std::size_t i = 0;
  while (i < n) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (ch == '\n') {
      quote = false;
      comment = false;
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
      if (ch == '"')
        quote = false;
      ++i;
      continue;
    }
    if (ch == '"') {
      styles[i] = kStyleString;
      quote = true;
      ++i;
      continue;
    }
    if (table.question && ch == '?') {
      styles[i] = kStyleKeyword;
      ++i;
      continue;
    }
    if (table.ampersand && ch == '&') {
      styles[i] = kStyleKeyword;
      ++i;
      continue;
    }
    if (is_digit(ch)) {
      while (i < n && is_digit(static_cast<unsigned char>(text[i]))) {
        styles[i] = kStyleNumber;
        ++i;
      }
      continue;
    }
    if (is_letter(ch)) {
      const std::size_t begin = i;
      std::size_t cursor = i;
      std::string word = read_word(table, text, cursor, n);
      if (table.period && cursor < n && text[cursor] == '.') {
        word.push_back('.');
        ++cursor;
      }
      const char* means = nullptr;
      const Kind kind = lookup(table, word, means);
      if (kind != Kind::None) {
        for (std::size_t at = begin; at < cursor; ++at)
          styles[at] = kStyleKeyword;
      }
      if (is_means(means, "REM")) {
        comment = true;
        for (std::size_t at = begin; at < n && text[at] != '\n'; ++at)
          styles[at] = kStyleComment;
      }
      i = cursor;
      continue;
    }
    if (table.period && ch == '.') {
      comment = true;
      while (i < n && text[i] != '\n') {
        styles[i] = kStyleComment;
        ++i;
      }
      continue;
    }
    ++i;
  }
  return styles;
}

}  // namespace codeit
