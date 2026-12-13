/* SPDX-License-Identifier: Unlicense */

#include "highlight.hpp"

#include <string>
#include <vector>

namespace codeit {
namespace {

constexpr unsigned kLineSlash = 1u << 0;
constexpr unsigned kBlockSlash = 1u << 1;
constexpr unsigned kLineHash = 1u << 2;
constexpr unsigned kLineDash = 1u << 3;
constexpr unsigned kLuaLong = 1u << 4;
constexpr unsigned kRubyBlock = 1u << 5;
constexpr unsigned kStrSingle = 1u << 6;
constexpr unsigned kStrDouble = 1u << 7;
constexpr unsigned kStrTriple = 1u << 8;
constexpr unsigned kStrTripleD = 1u << 9;
constexpr unsigned kTickRaw = 1u << 10;
constexpr unsigned kTickEsc = 1u << 11;
constexpr unsigned kCharLit = 1u << 12;
constexpr unsigned kRustRaw = 1u << 13;
constexpr unsigned kVerbatim = 1u << 14;
constexpr unsigned kNested = 1u << 15;
constexpr unsigned kRubySuffix = 1u << 16;
constexpr unsigned kFold = 1u << 17;
constexpr unsigned kPhpClose = 1u << 18;
constexpr unsigned kDoubled = 1u << 19;
constexpr unsigned kSingleRaw = 1u << 20;

struct WordRules {
  const char* const* words = nullptr;
  std::size_t count = 0;
  const char* const* extra = nullptr;
  std::size_t extra_count = 0;
  unsigned flags = 0;
};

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

void paint(std::vector<unsigned char>& styles, std::size_t from, std::size_t to,
           unsigned char style)
{
  if (from > styles.size())
    return;
  if (to > styles.size())
    to = styles.size();
  for (std::size_t i = from; i < to; ++i)
    styles[i] = style;
}

bool starts_at(const std::string& text, std::size_t i, const char* lit)
{
  std::size_t n = 0;
  while (lit[n] != '\0')
    ++n;
  if (i + n > text.size())
    return false;
  return text.compare(i, n, lit) == 0;
}

char fold_ascii(char ch)
{
  if (ch >= 'A' && ch <= 'Z')
    return static_cast<char>(ch - 'A' + 'a');
  return ch;
}

bool same_word(const std::string& word, const char* literal, bool fold)
{
  std::size_t n = 0;
  while (literal[n] != '\0')
    ++n;
  if (word.size() != n)
    return false;
  for (std::size_t i = 0; i < n; ++i) {
    const char left = fold ? fold_ascii(word[i]) : word[i];
    const char right = fold ? fold_ascii(literal[i]) : literal[i];
    if (left != right)
      return false;
  }
  return true;
}

bool listed(const char* const* words, std::size_t count, const std::string& word, bool fold)
{
  for (std::size_t i = 0; i < count; ++i) {
    if (same_word(word, words[i], fold))
      return true;
  }
  return false;
}

bool is_word(const WordRules& rules, const std::string& word)
{
  const bool fold = (rules.flags & kFold) != 0;
  if (rules.words != nullptr && listed(rules.words, rules.count, word, fold))
    return true;
  return rules.extra != nullptr && listed(rules.extra, rules.extra_count, word, fold);
}

std::size_t ident_end(const std::string& text, std::size_t i, unsigned flags)
{
  std::size_t end = i + 1;
  while (end < text.size() && is_ident(static_cast<unsigned char>(text[end])))
    ++end;
  if ((flags & kRubySuffix) != 0 && end < text.size() && (text[end] == '?' || text[end] == '!'))
    ++end;
  return end;
}

std::size_t number_end(const std::string& text, std::size_t i)
{
  const std::size_t n = text.size();
  std::size_t end = i + 1;
  const auto take = [&](auto pred) {
    while (end < n) {
      const unsigned char ch = static_cast<unsigned char>(text[end]);
      if (pred(ch)) {
        ++end;
        continue;
      }
      if (ch == '_' && end + 1 < n && pred(static_cast<unsigned char>(text[end + 1]))) {
        ++end;
        continue;
      }
      break;
    }
  };
  if (text[i] == '0' && end < n &&
      (text[end] == 'x' || text[end] == 'X' || text[end] == 'b' || text[end] == 'B' ||
       text[end] == 'o' || text[end] == 'O')) {
    const char mark = text[end];
    ++end;
    if (mark == 'x' || mark == 'X')
      take(is_hex);
    else
      take(is_digit);
    return end;
  }
  take(is_digit);
  if (end < n && text[end] == '.' && end + 1 < n &&
      is_digit(static_cast<unsigned char>(text[end + 1]))) {
    ++end;
    take(is_digit);
  }
  if (end < n && (text[end] == 'e' || text[end] == 'E')) {
    std::size_t exp = end + 1;
    if (exp < n && (text[exp] == '+' || text[exp] == '-'))
      ++exp;
    if (exp < n && is_digit(static_cast<unsigned char>(text[exp]))) {
      end = exp + 1;
      while (end < n && is_digit(static_cast<unsigned char>(text[end])))
        ++end;
    }
  }
  return end;
}

bool take_char(const std::string& text, std::size_t i, std::size_t& end)
{
  const std::size_t n = text.size();
  if (i + 2 >= n || text[i] != '\'')
    return false;
  std::size_t j = i + 1;
  if (text[j] == '\\') {
    if (j + 2 >= n || text[j + 2] != '\'')
      return false;
    end = j + 3;
    return true;
  }
  if (text[j] == '\'' || is_break(static_cast<unsigned char>(text[j])))
    return false;
  if (text[j + 1] != '\'')
    return false;
  end = j + 2;
  return true;
}

bool lua_open(const std::string& text, std::size_t i, int& eqs, std::size_t& end)
{
  if (i >= text.size() || text[i] != '[')
    return false;
  std::size_t j = i + 1;
  int count = 0;
  while (j < text.size() && text[j] == '=') {
    ++count;
    ++j;
  }
  if (j >= text.size() || text[j] != '[')
    return false;
  eqs = count;
  end = j + 1;
  return true;
}

bool lua_close(const std::string& text, std::size_t i, int eqs, std::size_t& end)
{
  if (eqs < 0 || i >= text.size() || text[i] != ']')
    return false;
  if (i + 1 + static_cast<std::size_t>(eqs) >= text.size())
    return false;
  for (int h = 0; h < eqs; ++h) {
    if (text[i + 1 + static_cast<std::size_t>(h)] != '=')
      return false;
  }
  if (text[i + 1 + static_cast<std::size_t>(eqs)] != ']')
    return false;
  end = i + 2 + static_cast<std::size_t>(eqs);
  return true;
}

bool rust_raw_at(const std::string& text, std::size_t i, int& hashes, std::size_t& quote)
{
  if (i > 0 && is_ident(static_cast<unsigned char>(text[i - 1])))
    return false;
  std::size_t at = i;
  if (text[at] == 'b' || text[at] == 'c') {
    if (at + 1 < text.size() && text[at + 1] == 'r')
      ++at;
    else
      return false;
  }
  if (at >= text.size() || text[at] != 'r')
    return false;
  ++at;
  int count = 0;
  while (at < text.size() && text[at] == '#') {
    ++count;
    ++at;
  }
  if (at >= text.size() || text[at] != '"')
    return false;
  hashes = count;
  quote = at;
  return true;
}

struct Str {
  bool on = false;
  char quote = 0;
  bool triple = false;
  bool raw = false;
  bool doubled = false;
  bool multi = false;
  bool hash_closer = false;
  int hashes = 0;
  int lua_eq = -1;

  void clear()
  {
    *this = Str();
  }
};

enum class Mode { Code, Line, Block };

const char* kPython[] = {"False",  "None",   "True",    "and",      "as",       "assert", "async",
                         "await",  "break",  "class",   "continue", "def",      "del",    "elif",
                         "else",   "except", "finally", "for",      "from",     "global", "if",
                         "import", "in",     "is",      "lambda",   "nonlocal", "not",    "or",
                         "pass",   "raise",  "return",  "try",      "while",    "with",   "yield"};
const char* kJavaScript[] = {"async",     "await",    "break",    "case",    "catch",      "class",
                             "const",     "continue", "debugger", "default", "delete",     "do",
                             "else",      "export",   "extends",  "false",   "finally",    "for",
                             "function",  "if",       "import",   "in",      "instanceof", "let",
                             "new",       "null",     "of",       "return",  "static",     "super",
                             "switch",    "this",     "throw",    "true",    "try",        "typeof",
                             "undefined", "var",      "void",     "while",   "yield"};
const char* kTypeScript[] = {
    "abstract",  "any",    "as",       "asserts",   "declare",   "enum",   "implements", "infer",
    "interface", "is",     "keyof",    "module",    "namespace", "never",  "override",   "private",
    "protected", "public", "readonly", "satisfies", "type",      "unique", "unknown"};
const char* kRuby[] = {"BEGIN", "END",      "alias", "and",    "begin", "break", "case",   "class",
                       "def",   "defined?", "do",    "else",   "elsif", "end",   "ensure", "false",
                       "for",   "if",       "in",    "module", "next",  "nil",   "not",    "or",
                       "redo",  "rescue",   "retry", "return", "self",  "super", "then",   "true",
                       "undef", "unless",   "until", "when",   "while", "yield"};
const char* kCSharp[] = {
    "abstract",  "as",      "async",     "await",     "base",     "bool",       "break",
    "byte",      "case",    "catch",     "char",      "checked",  "class",      "const",
    "continue",  "decimal", "default",   "delegate",  "do",       "double",     "else",
    "enum",      "event",   "explicit",  "extern",    "false",    "finally",    "fixed",
    "float",     "for",     "foreach",   "goto",      "if",       "implicit",   "in",
    "init",      "int",     "interface", "internal",  "is",       "lock",       "long",
    "namespace", "new",     "null",      "object",    "operator", "out",        "override",
    "params",    "private", "protected", "public",    "readonly", "record",     "ref",
    "return",    "sbyte",   "sealed",    "short",     "sizeof",   "stackalloc", "static",
    "string",    "struct",  "switch",    "this",      "throw",    "true",       "try",
    "typeof",    "uint",    "ulong",     "unchecked", "unsafe",   "ushort",     "using",
    "var",       "virtual", "void",      "volatile",  "while",    "yield"};
const char* kJava[] = {
    "abstract",  "assert", "boolean",      "break",      "byte",     "case",       "catch",
    "char",      "class",  "const",        "continue",   "default",  "do",         "double",
    "else",      "enum",   "extends",      "false",      "final",    "finally",    "float",
    "for",       "goto",   "if",           "implements", "import",   "instanceof", "int",
    "interface", "long",   "native",       "new",        "null",     "package",    "private",
    "protected", "public", "record",       "return",     "short",    "static",     "strictfp",
    "super",     "switch", "synchronized", "this",       "throw",    "throws",     "transient",
    "true",      "try",    "var",          "void",       "volatile", "while",      "yield"};
const char* kGo[] = {"break",  "case",        "chan",      "const",  "continue", "default", "defer",
                     "else",   "fallthrough", "false",     "for",    "func",     "go",      "goto",
                     "if",     "import",      "interface", "map",    "nil",      "package", "range",
                     "return", "select",      "struct",    "switch", "true",     "type",    "var"};
const char* kRust[] = {"Self", "as",   "async",  "await",  "break",  "const",  "continue", "crate",
                       "dyn",  "else", "enum",   "extern", "false",  "fn",     "for",      "if",
                       "impl", "in",   "let",    "loop",   "match",  "mod",    "move",     "mut",
                       "pub",  "ref",  "return", "self",   "static", "struct", "super",    "trait",
                       "true", "type", "unsafe", "use",    "where",  "while"};
const char* kPhp[] = {
    "abstract",     "and",        "array",     "as",        "break",      "callable",
    "case",         "catch",      "class",     "clone",     "const",      "continue",
    "declare",      "default",    "die",       "do",        "echo",       "else",
    "elseif",       "empty",      "enum",      "eval",      "exit",       "extends",
    "false",        "final",      "finally",   "fn",        "for",        "foreach",
    "function",     "global",     "goto",      "if",        "implements", "include",
    "include_once", "instanceof", "insteadof", "interface", "isset",      "list",
    "match",        "namespace",  "new",       "null",      "or",         "print",
    "private",      "protected",  "public",    "readonly",  "require",    "require_once",
    "return",       "static",     "switch",    "throw",     "trait",      "true",
    "try",          "use",        "var",       "while",     "xor",        "yield"};
const char* kKotlin[] = {
    "abstract",  "actual",  "as",          "break",    "by",        "catch",     "class",
    "companion", "const",   "constructor", "continue", "data",      "do",        "else",
    "enum",      "false",   "final",       "finally",  "for",       "fun",       "if",
    "import",    "in",      "init",        "inner",    "interface", "internal",  "is",
    "lateinit",  "null",    "object",      "open",     "operator",  "out",       "override",
    "package",   "private", "protected",   "public",   "return",    "sealed",    "super",
    "suspend",   "this",    "throw",       "true",     "try",       "typealias", "val",
    "var",       "vararg",  "when",        "where",    "while"};
const char* kSwift[] = {
    "Self",      "actor",       "any",       "as",       "associatedtype", "async",
    "await",     "break",       "case",      "catch",    "class",          "continue",
    "default",   "defer",       "deinit",    "do",       "else",           "enum",
    "extension", "fallthrough", "false",     "for",      "func",           "guard",
    "if",        "import",      "in",        "init",     "inout",          "internal",
    "is",        "let",         "nil",       "operator", "private",        "protocol",
    "public",    "repeat",      "rethrows",  "return",   "self",           "static",
    "struct",    "subscript",   "super",     "switch",   "throw",          "throws",
    "true",      "try",         "typealias", "var",      "where",          "while"};
const char* kDart[] = {
    "abstract", "as",         "assert",   "async",   "await",     "break",    "case",    "catch",
    "class",    "const",      "continue", "default", "do",        "else",     "enum",    "export",
    "extends",  "extension",  "external", "factory", "false",     "final",    "finally", "for",
    "if",       "implements", "import",   "in",      "interface", "is",       "late",    "library",
    "mixin",    "new",        "null",     "of",      "on",        "operator", "part",    "required",
    "return",   "sealed",     "set",      "static",  "super",     "switch",   "this",    "throw",
    "true",     "try",        "typedef",  "var",     "void",      "while",    "with",    "yield"};
const char* kLua[] = {"and",      "break",  "do",   "else", "elseif", "end",  "false", "for",
                      "function", "goto",   "if",   "in",   "local",  "nil",  "not",   "or",
                      "repeat",   "return", "then", "true", "until",  "while"};
const char* kPerl[] = {"and",     "cmp",    "die",   "do",  "else",    "elsif", "eq",      "for",
                       "foreach", "ge",     "gt",    "if",  "le",      "lt",    "my",      "ne",
                       "next",    "not",    "or",    "our", "package", "print", "require", "return",
                       "sub",     "unless", "until", "use", "while"};
const char* kShell[] = {"case",   "coproc", "do",   "done",     "elif", "else",
                        "esac",   "fi",     "for",  "function", "if",   "in",
                        "select", "then",   "time", "until",    "while"};
const char* kSql[] = {
    "all",    "alter",      "and",         "as",        "begin",  "between",  "by",     "case",
    "commit", "constraint", "create",      "default",   "delete", "distinct", "drop",   "else",
    "end",    "exists",     "foreign",     "from",      "full",   "group",    "having", "in",
    "index",  "inner",      "insert",      "into",      "is",     "join",     "key",    "left",
    "like",   "limit",      "not",         "null",      "offset", "on",       "or",     "order",
    "outer",  "primary",    "references",  "returning", "right",  "rollback", "select", "set",
    "table",  "then",       "transaction", "union",     "update", "values",   "view",   "when",
    "where",  "with"};
const char* kJson[] = {"false", "null", "true"};

template <std::size_t N>
const char* const* bind_words(const char* (&words)[N], std::size_t& count)
{
  count = N;
  return words;
}

bool rules_of(Language language, WordRules& rules)
{
  rules = WordRules();
  unsigned flags = 0;
  switch (language) {
    case Language::Python:
      rules.words = bind_words(kPython, rules.count);
      flags = kLineHash | kStrSingle | kStrDouble | kStrTriple;
      break;
    case Language::JavaScript:
      rules.words = bind_words(kJavaScript, rules.count);
      flags = kLineSlash | kBlockSlash | kStrSingle | kStrDouble | kTickEsc;
      break;
    case Language::TypeScript:
      rules.words = bind_words(kJavaScript, rules.count);
      rules.extra = bind_words(kTypeScript, rules.extra_count);
      flags = kLineSlash | kBlockSlash | kStrSingle | kStrDouble | kTickEsc;
      break;
    case Language::Ruby:
      rules.words = bind_words(kRuby, rules.count);
      flags = kLineHash | kRubyBlock | kStrSingle | kStrDouble | kRubySuffix;
      break;
    case Language::CSharp:
      rules.words = bind_words(kCSharp, rules.count);
      flags = kLineSlash | kBlockSlash | kCharLit | kStrDouble | kVerbatim;
      break;
    case Language::Java:
      rules.words = bind_words(kJava, rules.count);
      flags = kLineSlash | kBlockSlash | kCharLit | kStrDouble | kStrTripleD;
      break;
    case Language::Go:
      rules.words = bind_words(kGo, rules.count);
      flags = kLineSlash | kBlockSlash | kCharLit | kStrDouble | kTickRaw;
      break;
    case Language::Rust:
      rules.words = bind_words(kRust, rules.count);
      flags = kLineSlash | kBlockSlash | kNested | kCharLit | kStrDouble | kRustRaw;
      break;
    case Language::Php:
      rules.words = bind_words(kPhp, rules.count);
      flags = kLineSlash | kBlockSlash | kLineHash | kStrSingle | kStrDouble | kPhpClose;
      break;
    case Language::Kotlin:
      rules.words = bind_words(kKotlin, rules.count);
      flags = kLineSlash | kBlockSlash | kCharLit | kStrDouble | kStrTripleD;
      break;
    case Language::Swift:
      rules.words = bind_words(kSwift, rules.count);
      flags = kLineSlash | kBlockSlash | kStrDouble | kStrTripleD;
      break;
    case Language::Dart:
      rules.words = bind_words(kDart, rules.count);
      flags = kLineSlash | kBlockSlash | kStrSingle | kStrDouble | kStrTripleD;
      break;
    case Language::Lua:
      rules.words = bind_words(kLua, rules.count);
      flags = kLuaLong | kStrSingle | kStrDouble;
      break;
    case Language::Perl:
      rules.words = bind_words(kPerl, rules.count);
      flags = kLineHash | kStrSingle | kStrDouble;
      break;
    case Language::Shell:
      rules.words = bind_words(kShell, rules.count);
      flags = kLineHash | kStrSingle | kStrDouble | kSingleRaw;
      break;
    case Language::Sql:
      rules.words = bind_words(kSql, rules.count);
      flags = kLineDash | kBlockSlash | kStrSingle | kDoubled | kFold;
      break;
    case Language::Json:
      rules.words = bind_words(kJson, rules.count);
      flags = kStrDouble;
      break;
    case Language::Yaml:
      rules.words = bind_words(kJson, rules.count);
      flags = kLineHash | kStrSingle | kStrDouble;
      break;
    case Language::Toml:
      rules.words = bind_words(kJson, rules.count);
      flags = kLineHash | kStrSingle | kStrDouble | kStrTriple;
      break;
    default:
      return false;
  }
  rules.flags = flags;
  return true;
}

std::size_t paint_words(std::vector<unsigned char>& styles, const std::string& text,
                        std::size_t from, const WordRules& rules)
{
  const std::size_t n = text.size();
  const unsigned flags = rules.flags;
  Mode mode = Mode::Code;
  bool ruby = false;
  int nest = 0;
  int lua_eq = -1;
  bool line_start = from == 0 || (from > 0 && is_break(static_cast<unsigned char>(text[from - 1])));
  Str str;
  std::size_t i = from;
  while (i < n) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (is_break(ch)) {
      if (mode == Mode::Line) {
        styles[i] = kStyleDefault;
        mode = Mode::Code;
      } else if (mode == Mode::Block)
        styles[i] = kStyleComment;
      else if (str.on && str.multi)
        styles[i] = kStyleString;
      else if (str.on) {
        styles[i] = kStyleDefault;
        str.clear();
      } else
        styles[i] = kStyleDefault;
      line_start = true;
      ++i;
      continue;
    }
    const bool at_bol = line_start;
    line_start = false;

    if (mode == Mode::Line) {
      styles[i] = kStyleComment;
      ++i;
      continue;
    }
    if (mode == Mode::Block) {
      if (ruby && at_bol && starts_at(text, i, "=end")) {
        const std::size_t end = i + 4;
        if (end >= n || !is_ident(static_cast<unsigned char>(text[end]))) {
          paint(styles, i, end, kStyleComment);
          i = end;
          mode = Mode::Code;
          ruby = false;
          continue;
        }
      }
      if (lua_eq >= 0) {
        std::size_t end = i;
        if (lua_close(text, i, lua_eq, end)) {
          paint(styles, i, end, kStyleComment);
          i = end;
          mode = Mode::Code;
          lua_eq = -1;
          continue;
        }
        styles[i] = kStyleComment;
        ++i;
        continue;
      }
      if ((flags & kNested) != 0 && ch == '/' && i + 1 < n && text[i + 1] == '*') {
        styles[i] = kStyleComment;
        styles[i + 1] = kStyleComment;
        ++nest;
        i += 2;
        continue;
      }
      styles[i] = kStyleComment;
      if (ch == '*' && i + 1 < n && text[i + 1] == '/') {
        styles[i + 1] = kStyleComment;
        i += 2;
        if (nest > 0)
          --nest;
        if (nest <= 0) {
          mode = Mode::Code;
          nest = 0;
        }
        continue;
      }
      ++i;
      continue;
    }
    if (str.on) {
      styles[i] = kStyleString;
      if (!str.raw && ch == '\\' && i + 1 < n) {
        styles[i + 1] = kStyleString;
        i += 2;
        continue;
      }
      if (str.lua_eq >= 0) {
        std::size_t end = i;
        if (lua_close(text, i, str.lua_eq, end)) {
          paint(styles, i, end, kStyleString);
          i = end;
          str.clear();
          continue;
        }
        ++i;
        continue;
      }
      if (str.hash_closer && ch == '"') {
        bool closed = true;
        for (int h = 0; h < str.hashes; ++h) {
          if (i + 1 + static_cast<std::size_t>(h) >= n ||
              text[i + 1 + static_cast<std::size_t>(h)] != '#')
            closed = false;
        }
        if (closed) {
          const std::size_t end = i + 1 + static_cast<std::size_t>(str.hashes);
          paint(styles, i, end, kStyleString);
          i = end;
          str.clear();
          continue;
        }
        ++i;
        continue;
      }
      if (str.triple && i + 2 < n && text[i] == str.quote && text[i + 1] == str.quote &&
          text[i + 2] == str.quote) {
        paint(styles, i, i + 3, kStyleString);
        i += 3;
        str.clear();
        continue;
      }
      if (!str.triple && !str.hash_closer && str.doubled && text[i] == str.quote && i + 1 < n &&
          text[i + 1] == str.quote) {
        styles[i + 1] = kStyleString;
        i += 2;
        continue;
      }
      if (!str.triple && !str.hash_closer && text[i] == str.quote) {
        str.clear();
        ++i;
        continue;
      }
      ++i;
      continue;
    }

    if (at_bol && (flags & kRubyBlock) != 0 && starts_at(text, i, "=begin")) {
      const std::size_t end = i + 6;
      if (end >= n || !is_ident(static_cast<unsigned char>(text[end]))) {
        paint(styles, i, end, kStyleComment);
        i = end;
        mode = Mode::Block;
        ruby = true;
        lua_eq = -1;
        continue;
      }
    }
    if ((flags & kPhpClose) != 0 && ch == '?' && i + 1 < n && text[i + 1] == '>')
      return i;
    if ((flags & kLineHash) != 0 && ch == '#') {
      mode = Mode::Line;
      styles[i] = kStyleComment;
      ++i;
      continue;
    }
    if ((flags & kLineSlash) != 0 && ch == '/' && i + 1 < n && text[i + 1] == '/') {
      mode = Mode::Line;
      styles[i] = kStyleComment;
      styles[i + 1] = kStyleComment;
      i += 2;
      continue;
    }
    if ((flags & kBlockSlash) != 0 && ch == '/' && i + 1 < n && text[i + 1] == '*') {
      mode = Mode::Block;
      ruby = false;
      lua_eq = -1;
      nest = 1;
      styles[i] = kStyleComment;
      styles[i + 1] = kStyleComment;
      i += 2;
      continue;
    }
    if ((flags & kLuaLong) != 0 && ch == '-' && i + 1 < n && text[i + 1] == '-') {
      int eqs = 0;
      std::size_t end = i;
      if (lua_open(text, i + 2, eqs, end)) {
        paint(styles, i, end, kStyleComment);
        i = end;
        mode = Mode::Block;
        ruby = false;
        lua_eq = eqs;
        continue;
      }
      mode = Mode::Line;
      styles[i] = kStyleComment;
      styles[i + 1] = kStyleComment;
      i += 2;
      continue;
    }
    if ((flags & kLineDash) != 0 && ch == '-' && i + 1 < n && text[i + 1] == '-') {
      mode = Mode::Line;
      styles[i] = kStyleComment;
      styles[i + 1] = kStyleComment;
      i += 2;
      continue;
    }
    if ((flags & kLuaLong) != 0 && ch == '[') {
      int eqs = 0;
      std::size_t end = i;
      if (lua_open(text, i, eqs, end)) {
        paint(styles, i, end, kStyleString);
        i = end;
        str.on = true;
        str.raw = true;
        str.multi = true;
        str.lua_eq = eqs;
        continue;
      }
    }
    if ((flags & kRustRaw) != 0 && (ch == 'r' || ch == 'b' || ch == 'c')) {
      int hashes = 0;
      std::size_t quote = i;
      if (rust_raw_at(text, i, hashes, quote)) {
        paint(styles, i, quote + 1, kStyleString);
        i = quote + 1;
        str.on = true;
        str.quote = '"';
        str.raw = true;
        str.multi = true;
        str.hash_closer = true;
        str.hashes = hashes;
        continue;
      }
    }
    if ((flags & kVerbatim) != 0 && (ch == '@' || ch == '$')) {
      std::size_t j = i + 1;
      if (j < n && text[i] == '$' && text[j] == '@')
        ++j;
      else if (j < n && text[i] == '@' && text[j] == '$')
        ++j;
      if (j < n && text[j] == '"') {
        const bool verb = text[i] == '@' || (j > i + 1 && text[j - 1] == '@');
        paint(styles, i, j + 1, kStyleString);
        i = j + 1;
        str.on = true;
        str.quote = '"';
        str.raw = verb;
        str.doubled = verb;
        str.multi = verb;
        continue;
      }
    }
    if (ch == '"' && ((flags & (kStrDouble | kStrTriple | kStrTripleD)) != 0)) {
      const bool triple = ((flags & (kStrTriple | kStrTripleD)) != 0) && i + 2 < n &&
                          text[i + 1] == '"' && text[i + 2] == '"';
      if (triple) {
        paint(styles, i, i + 3, kStyleString);
        i += 3;
        str.on = true;
        str.quote = '"';
        str.triple = true;
        str.multi = true;
        continue;
      }
      if ((flags & kStrDouble) != 0) {
        styles[i] = kStyleString;
        ++i;
        str.on = true;
        str.quote = '"';
        continue;
      }
    }
    if (ch == '\'') {
      const bool triple =
          ((flags & kStrTriple) != 0) && i + 2 < n && text[i + 1] == '\'' && text[i + 2] == '\'';
      if (triple) {
        paint(styles, i, i + 3, kStyleString);
        i += 3;
        str.on = true;
        str.quote = '\'';
        str.triple = true;
        str.multi = true;
        continue;
      }
      if ((flags & kStrSingle) != 0) {
        styles[i] = kStyleString;
        ++i;
        str.on = true;
        str.quote = '\'';
        str.raw = (flags & kSingleRaw) != 0;
        str.doubled = (flags & kDoubled) != 0;
        continue;
      }
      if ((flags & kCharLit) != 0) {
        std::size_t end = i;
        if (take_char(text, i, end)) {
          paint(styles, i, end, kStyleString);
          i = end;
          continue;
        }
        styles[i] = kStyleDefault;
        ++i;
        continue;
      }
    }
    if ((flags & (kTickRaw | kTickEsc)) != 0 && ch == '`') {
      styles[i] = kStyleString;
      ++i;
      str.on = true;
      str.quote = '`';
      str.raw = (flags & kTickRaw) != 0;
      str.multi = true;
      continue;
    }
    if (is_ident_start(ch)) {
      const std::size_t end = ident_end(text, i, flags);
      const std::string word = text.substr(i, end - i);
      const bool escaped = i > 0 && (text[i - 1] == '$' || text[i - 1] == '@');
      paint(styles, i, end, !escaped && is_word(rules, word) ? kStyleKeyword : kStyleDefault);
      i = end;
      continue;
    }
    if (is_digit(ch)) {
      const std::size_t end = number_end(text, i);
      paint(styles, i, end, kStyleNumber);
      i = end;
      continue;
    }
    styles[i] = kStyleDefault;
    ++i;
  }
  return i;
}

bool php_opener(const std::string& text, std::size_t i, std::size_t& end)
{
  if (!starts_at(text, i, "<?"))
    return false;
  std::size_t j = i + 2;
  if (j < text.size() && text[j] == '=') {
    end = j + 1;
    return true;
  }
  if (j + 3 <= text.size()) {
    const char a = fold_ascii(text[j]);
    const char b = fold_ascii(text[j + 1]);
    const char c = fold_ascii(text[j + 2]);
    if (a == 'p' && b == 'h' && c == 'p') {
      const std::size_t after = j + 3;
      if (after >= text.size() || !is_ident(static_cast<unsigned char>(text[after]))) {
        end = after;
        return true;
      }
    }
  }
  end = i + 2;
  return true;
}

void paint_tag(std::vector<unsigned char>& styles, const std::string& text, std::size_t& i)
{
  const std::size_t n = text.size();
  styles[i] = kStylePreprocessor;
  ++i;
  if (i < n && text[i] == '/') {
    styles[i] = kStylePreprocessor;
    ++i;
  }
  if (i < n && is_ident_start(static_cast<unsigned char>(text[i]))) {
    const std::size_t end = ident_end(text, i, 0);
    paint(styles, i, end, kStyleKeyword);
    i = end;
  }
  while (i < n && text[i] != '>') {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (ch == '"' || ch == '\'') {
      const char quote = text[i];
      styles[i] = kStyleString;
      ++i;
      while (i < n && text[i] != quote && text[i] != '>') {
        styles[i] = kStyleString;
        if (text[i] == '\\' && i + 1 < n && text[i + 1] != '>') {
          styles[i + 1] = kStyleString;
          i += 2;
          continue;
        }
        ++i;
      }
      if (i < n && text[i] == quote) {
        styles[i] = kStyleString;
        ++i;
      }
      continue;
    }
    styles[i] = kStyleDefault;
    ++i;
  }
  if (i < n && text[i] == '>') {
    styles[i] = kStylePreprocessor;
    ++i;
  }
}

void paint_markup(std::vector<unsigned char>& styles, const std::string& text, bool php)
{
  const std::size_t n = text.size();
  WordRules php_rules;
  if (php)
    rules_of(Language::Php, php_rules);
  std::size_t i = 0;
  while (i < n) {
    if (php && text[i] == '<') {
      std::size_t end = i;
      if (php_opener(text, i, end)) {
        paint(styles, i, end, kStylePreprocessor);
        i = paint_words(styles, text, end, php_rules);
        if (i + 1 < n && text[i] == '?' && text[i + 1] == '>') {
          styles[i] = kStylePreprocessor;
          styles[i + 1] = kStylePreprocessor;
          i += 2;
        } else if (i < n && !(i + 1 < n && text[i] == '?' && text[i + 1] == '>')) {
          if (i == end)
            ++i;
        }
        continue;
      }
    }
    if (starts_at(text, i, "<!--")) {
      std::size_t end = i + 4;
      while (end + 2 < n && !(text[end] == '-' && text[end + 1] == '-' && text[end + 2] == '>'))
        ++end;
      if (end + 2 < n)
        end += 3;
      else
        end = n;
      paint(styles, i, end, kStyleComment);
      i = end;
      continue;
    }
    if (text[i] == '<' && i + 1 < n && text[i + 1] == '!') {
      std::size_t end = i + 2;
      while (end < n && text[end] != '>')
        ++end;
      if (end < n)
        ++end;
      paint(styles, i, end, kStylePreprocessor);
      i = end;
      continue;
    }
    if (!php && text[i] == '<' && i + 1 < n && text[i + 1] == '?') {
      std::size_t end = i + 2;
      while (end + 1 < n && !(text[end] == '?' && text[end + 1] == '>'))
        ++end;
      if (end + 1 < n)
        end += 2;
      else
        end = n;
      paint(styles, i, end, kStylePreprocessor);
      i = end;
      continue;
    }
    if (text[i] == '<' && i + 1 < n &&
        (text[i + 1] == '/' || is_ident_start(static_cast<unsigned char>(text[i + 1])))) {
      paint_tag(styles, text, i);
      continue;
    }
    styles[i] = kStyleDefault;
    ++i;
  }
}

void paint_css(std::vector<unsigned char>& styles, const std::string& text)
{
  const std::size_t n = text.size();
  bool line = false;
  bool block = false;
  char quote = 0;
  std::size_t i = 0;
  while (i < n) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (is_break(ch)) {
      styles[i] = block || quote != 0 ? (block ? kStyleComment : kStyleString) : kStyleDefault;
      if (quote != 0)
        quote = 0;
      line = false;
      ++i;
      continue;
    }
    if (line || block) {
      styles[i] = kStyleComment;
      if (block && ch == '*' && i + 1 < n && text[i + 1] == '/') {
        styles[i + 1] = kStyleComment;
        i += 2;
        block = false;
        continue;
      }
      ++i;
      continue;
    }
    if (quote != 0) {
      styles[i] = kStyleString;
      if (ch == '\\' && i + 1 < n && !is_break(static_cast<unsigned char>(text[i + 1]))) {
        styles[i + 1] = kStyleString;
        i += 2;
        continue;
      }
      if (text[i] == quote)
        quote = 0;
      ++i;
      continue;
    }
    if (ch == '/' && i + 1 < n && text[i + 1] == '/') {
      styles[i] = kStyleComment;
      styles[i + 1] = kStyleComment;
      line = true;
      i += 2;
      continue;
    }
    if (ch == '/' && i + 1 < n && text[i + 1] == '*') {
      styles[i] = kStyleComment;
      styles[i + 1] = kStyleComment;
      block = true;
      i += 2;
      continue;
    }
    if (ch == '"' || ch == '\'') {
      quote = text[i];
      styles[i] = kStyleString;
      ++i;
      continue;
    }
    if (ch == '#') {
      std::size_t j = i + 1;
      while (j < n && is_hex(static_cast<unsigned char>(text[j])))
        ++j;
      const std::size_t len = j - (i + 1);
      if (len == 3 || len == 4 || len == 6 || len == 8) {
        paint(styles, i, j, kStyleNumber);
        i = j;
        continue;
      }
    }
    if (ch == '@' && i + 1 < n && is_ident_start(static_cast<unsigned char>(text[i + 1]))) {
      const std::size_t end = ident_end(text, i + 1, 0);
      paint(styles, i, end, kStylePreprocessor);
      i = end;
      continue;
    }
    if (is_digit(ch)) {
      const std::size_t end = number_end(text, i);
      paint(styles, i, end, kStyleNumber);
      i = end;
      continue;
    }
    styles[i] = kStyleDefault;
    ++i;
  }
}

}  // namespace

bool try_highlight_source(Language language, const std::string& text,
                          std::vector<unsigned char>& styles)
{
  if (language == Language::Html || language == Language::Xml) {
    styles.assign(text.size(), kStyleDefault);
    paint_markup(styles, text, false);
    return true;
  }
  if (language == Language::Php) {
    styles.assign(text.size(), kStyleDefault);
    paint_markup(styles, text, true);
    return true;
  }
  if (language == Language::Css) {
    styles.assign(text.size(), kStyleDefault);
    paint_css(styles, text);
    return true;
  }
  WordRules rules;
  if (!rules_of(language, rules))
    return false;
  styles.assign(text.size(), kStyleDefault);
  paint_words(styles, text, 0, rules);
  return true;
}

}  // namespace codeit
