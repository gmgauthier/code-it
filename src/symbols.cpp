/* SPDX-License-Identifier: Unlicense */

#include "symbols.hpp"

#include "highlight.hpp"

#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>

namespace codeit {
namespace {

bool is_break(const std::string& text, std::size_t index)
{
  if (index >= text.size())
    return false;
  if (text[index] == '\n')
    return true;
  return text[index] == '\r' && (index + 1 == text.size() || text[index + 1] != '\n');
}

bool is_ident_start(unsigned char ch)
{
  return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

bool is_ident(unsigned char ch)
{
  return is_ident_start(ch) || (ch >= '0' && ch <= '9');
}

bool is_gap(unsigned char ch)
{
  return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
}

bool excluded_call(const std::string& word)
{
  return word == "if" || word == "while" || word == "for" || word == "switch" || word == "return" ||
         word == "sizeof" || word == "catch" || word == "defined";
}

std::string kind_of(const std::string& word)
{
  if (word == "struct")
    return "struct";
  if (word == "enum")
    return "enum";
  if (word == "union")
    return "union";
  if (word == "class")
    return "class";
  if (word == "namespace")
    return "namespace";
  return {};
}

void bump(const std::string& text, std::size_t index, int& line)
{
  if (is_break(text, index))
    ++line;
}

std::size_t skip_noise(const std::string& text, const std::vector<unsigned char>& styles,
                       std::size_t index, int& line)
{
  while (index < text.size()) {
    const unsigned char style = styles[index];
    const unsigned char ch = static_cast<unsigned char>(text[index]);
    if (style != kStyleComment && style != kStyleString && !is_gap(ch))
      break;
    bump(text, index, line);
    ++index;
  }
  return index;
}

bool opens_body(const std::string& text, const std::vector<unsigned char>& styles,
                std::size_t paren, int from_line)
{
  int depth = 0;
  int line = from_line;
  bool closed = false;
  for (std::size_t k = paren; k < text.size(); ++k) {
    if (is_break(text, k)) {
      ++line;
      if (line > from_line + 8)
        return false;
    }
    const unsigned char style = styles[k];
    if (style == kStyleComment || style == kStyleString)
      continue;
    const char ch = text[k];
    if (ch == '(')
      ++depth;
    else if (ch == ')') {
      if (depth > 0)
        --depth;
      if (depth == 0)
        closed = true;
    } else if (ch == '{')
      return closed;
    else if (ch == ';')
      return false;
  }
  return false;
}

void add_define(const std::string& text, const std::vector<unsigned char>& styles,
                std::size_t begin, int line, std::vector<Symbol>& out)
{
  std::size_t i = begin;
  int at = line;
  while (i < text.size() && styles[i] == kStylePreprocessor &&
         (text[i] == ' ' || text[i] == '\t')) {
    bump(text, i, at);
    ++i;
  }
  if (i >= text.size() || text[i] != '#')
    return;
  bump(text, i, at);
  ++i;
  while (i < text.size() && styles[i] == kStylePreprocessor &&
         (text[i] == ' ' || text[i] == '\t')) {
    bump(text, i, at);
    ++i;
  }
  std::size_t word = i;
  while (word < text.size() && styles[word] == kStylePreprocessor &&
         is_ident(static_cast<unsigned char>(text[word])))
    ++word;
  if (text.compare(i, word - i, "define") != 0)
    return;
  i = word;
  while (i < text.size() && styles[i] == kStylePreprocessor &&
         (text[i] == ' ' || text[i] == '\t')) {
    bump(text, i, at);
    ++i;
  }
  if (i >= text.size() || styles[i] != kStylePreprocessor ||
      !is_ident_start(static_cast<unsigned char>(text[i])))
    return;
  word = i + 1;
  while (word < text.size() && styles[word] == kStylePreprocessor &&
         is_ident(static_cast<unsigned char>(text[word])))
    ++word;
  Symbol symbol;
  symbol.name = text.substr(i, word - i);
  symbol.kind = "macro";
  symbol.line = at;
  out.push_back(std::move(symbol));
}

std::vector<Symbol> scan_c(const std::string& text, const std::vector<unsigned char>& styles)
{
  std::vector<Symbol> out;
  int line = 1;
  std::size_t i = 0;
  while (i < text.size()) {
    const unsigned char style = styles[i];
    if (style == kStylePreprocessor && (i == 0 || styles[i - 1] != kStylePreprocessor)) {
      const int start = line;
      add_define(text, styles, i, start, out);
      while (i < text.size() && styles[i] == kStylePreprocessor) {
        bump(text, i, line);
        ++i;
      }
      continue;
    }
    if (style == kStyleComment || style == kStyleString || style == kStyleCode) {
      bump(text, i, line);
      ++i;
      continue;
    }
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (style == kStyleKeyword && is_ident_start(ch)) {
      std::size_t end = i + 1;
      while (end < text.size() && styles[end] == kStyleKeyword &&
             is_ident(static_cast<unsigned char>(text[end])))
        ++end;
      const std::string word = text.substr(i, end - i);
      const std::string kind = kind_of(word);
      const int name_line = line;
      i = end;
      if (!kind.empty()) {
        int look_line = name_line;
        const std::size_t name_at = skip_noise(text, styles, i, look_line);
        if (name_at < text.size() && styles[name_at] == kStyleDefault &&
            is_ident_start(static_cast<unsigned char>(text[name_at]))) {
          std::size_t stop = name_at + 1;
          while (stop < text.size() && styles[stop] == kStyleDefault &&
                 is_ident(static_cast<unsigned char>(text[stop])))
            ++stop;
          Symbol symbol;
          symbol.name = text.substr(name_at, stop - name_at);
          symbol.kind = kind;
          symbol.line = look_line;
          out.push_back(std::move(symbol));
        }
      }
      continue;
    }
    if (style == kStyleDefault && is_ident_start(ch)) {
      std::size_t end = i + 1;
      while (end < text.size() && styles[end] == kStyleDefault &&
             is_ident(static_cast<unsigned char>(text[end])))
        ++end;
      const std::string word = text.substr(i, end - i);
      const int name_line = line;
      int look_line = name_line;
      const std::size_t after = skip_noise(text, styles, end, look_line);
      if (!excluded_call(word) && after < text.size() && text[after] == '(' &&
          opens_body(text, styles, after, name_line)) {
        Symbol symbol;
        symbol.name = word;
        symbol.kind = "function";
        symbol.line = name_line;
        out.push_back(std::move(symbol));
      }
      i = end;
      continue;
    }
    bump(text, i, line);
    ++i;
  }
  return out;
}

std::vector<Symbol> scan_make(const std::string& text, const std::vector<unsigned char>& styles)
{
  std::vector<Symbol> out;
  int line_no = 1;
  std::size_t line = 0;
  while (line < text.size()) {
    std::size_t end = line;
    while (end < text.size() && text[end] != '\n' && text[end] != '\r')
      ++end;
    if (line < end && text[line] != '\t') {
      std::size_t colon = std::string::npos;
      int depth = 0;
      for (std::size_t i = line; i < end; ++i) {
        if (styles[i] == kStyleComment && depth == 0)
          break;
        if (text[i] == '$' && i + 1 < end && (text[i + 1] == '(' || text[i + 1] == '{')) {
          ++depth;
          ++i;
          continue;
        }
        if (depth > 0 && (text[i] == ')' || text[i] == '}')) {
          --depth;
          continue;
        }
        if (depth == 0 && text[i] == ':' && styles[i] != kStyleComment) {
          const char next = i + 1 < end ? text[i + 1] : '\0';
          if (next != '=' && next != ':') {
            colon = i;
            break;
          }
        }
      }
      if (colon != std::string::npos) {
        std::size_t at = line;
        while (at < colon && (text[at] == ' ' || text[at] == '\t'))
          ++at;
        std::size_t stop = at;
        while (stop < colon && text[stop] != ' ' && text[stop] != '\t')
          ++stop;
        if (stop > at) {
          Symbol symbol;
          symbol.name = text.substr(at, stop - at);
          symbol.kind = "target";
          symbol.line = line_no;
          out.push_back(std::move(symbol));
        }
      }
    }
    if (end < text.size() && text[end] == '\r')
      ++end;
    if (end < text.size() && text[end] == '\n')
      ++end;
    line = end;
    ++line_no;
  }
  return out;
}

std::string heading_text(const std::string& text, std::size_t from, std::size_t end)
{
  std::size_t i = from;
  while (i < end && text[i] == ' ')
    ++i;
  while (i < end && text[i] == '#')
    ++i;
  while (i < end && (text[i] == ' ' || text[i] == '\t'))
    ++i;
  std::size_t stop = end;
  while (stop > i && (text[stop - 1] == ' ' || text[stop - 1] == '\t' || text[stop - 1] == '#'))
    --stop;
  while (stop > i && (text[stop - 1] == ' ' || text[stop - 1] == '\t'))
    --stop;
  return text.substr(i, stop - i);
}

std::vector<Symbol> scan_markdown(const std::string& text, const std::vector<unsigned char>& styles)
{
  std::vector<Symbol> out;
  int line_no = 1;
  std::size_t line = 0;
  while (line < text.size()) {
    std::size_t end = line;
    while (end < text.size() && text[end] != '\n' && text[end] != '\r')
      ++end;
    std::size_t at = line;
    while (at < end && text[at] == ' ')
      ++at;
    if (at < end && styles[at] == kStyleHeading) {
      const std::string name = heading_text(text, line, end);
      if (!name.empty()) {
        Symbol symbol;
        symbol.name = name;
        symbol.kind = "heading";
        symbol.line = line_no;
        out.push_back(std::move(symbol));
      }
    }
    if (end < text.size() && text[end] == '\r')
      ++end;
    if (end < text.size() && text[end] == '\n')
      ++end;
    line = end;
    ++line_no;
  }
  return out;
}

void sort_symbols(std::vector<Symbol>& symbols)
{
  std::sort(symbols.begin(), symbols.end(), [](const Symbol& left, const Symbol& right) {
    if (left.line != right.line)
      return left.line < right.line;
    return left.name < right.name;
  });
}

std::string ctags_kind(const std::string& field)
{
  std::string kind = field;
  const auto tab = kind.find('\t');
  if (tab != std::string::npos)
    kind = kind.substr(0, tab);
  const auto space = kind.find(' ');
  if (space != std::string::npos)
    kind = kind.substr(0, space);
  if (kind == "f" || kind == "function" || kind == "p" || kind == "prototype")
    return "function";
  if (kind == "d" || kind == "macro")
    return "macro";
  if (kind == "s" || kind == "struct")
    return "struct";
  if (kind == "g" || kind == "enum" || kind == "enumeration")
    return "enum";
  if (kind == "u" || kind == "union")
    return "union";
  if (kind == "c" || kind == "class")
    return "class";
  if (kind == "n" || kind == "namespace")
    return "namespace";
  return {};
}

int ctags_line(const std::string& field)
{
  if (field.empty() || field[0] < '0' || field[0] > '9')
    return 0;
  int line = 0;
  for (std::size_t i = 0; i < field.size(); ++i) {
    if (field[i] < '0' || field[i] > '9')
      break;
    if (line > 100000000)
      return 0;
    line = line * 10 + (field[i] - '0');
  }
  return line;
}

}  // namespace

std::vector<Symbol> scan_symbols(Language language, const std::string& text,
                                 const std::vector<unsigned char>& styles)
{
  if (styles.size() != text.size())
    return {};
  std::vector<Symbol> symbols;
  if (language == Language::C89 || language == Language::Cpp)
    symbols = scan_c(text, styles);
  else if (language == Language::Make)
    symbols = scan_make(text, styles);
  else if (language == Language::Markdown)
    symbols = scan_markdown(text, styles);
  sort_symbols(symbols);
  return symbols;
}

std::vector<Symbol> parse_ctags(const std::string& output)
{
  std::vector<Symbol> symbols;
  std::size_t at = 0;
  while (at < output.size()) {
    std::size_t end = output.find('\n', at);
    if (end == std::string::npos)
      end = output.size();
    std::string line = output.substr(at, end - at);
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    at = end < output.size() ? end + 1 : output.size();
    if (line.empty() || line[0] == '!')
      continue;
    std::string parts[4];
    std::size_t field = 0;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= line.size() && field < 4; ++i) {
      if (i == line.size() || line[i] == '\t') {
        parts[field] = line.substr(start, i - start);
        ++field;
        start = i + 1;
      }
    }
    if (field < 4 || parts[0].empty())
      continue;
    const int number = ctags_line(parts[2]);
    const std::string kind = ctags_kind(parts[3]);
    if (number < 1 || kind.empty())
      continue;
    Symbol symbol;
    symbol.name = parts[0];
    symbol.kind = kind;
    symbol.line = number;
    symbols.push_back(std::move(symbol));
  }
  return symbols;
}

std::vector<Symbol> symbols_from_ctags(const std::string& path)
{
  if (path.empty())
    return {};
  int pipes[2] = {-1, -1};
  if (pipe(pipes) != 0)
    return {};
  const pid_t pid = fork();
  if (pid < 0) {
    close(pipes[0]);
    close(pipes[1]);
    return {};
  }
  if (pid == 0) {
    const int sink = open("/dev/null", O_RDWR);
    if (sink >= 0) {
      dup2(sink, STDIN_FILENO);
      dup2(sink, STDERR_FILENO);
      if (sink > 2)
        close(sink);
    }
    dup2(pipes[1], STDOUT_FILENO);
    close(pipes[0]);
    close(pipes[1]);
    execlp("ctags", "ctags", "-f", "-", "-n", path.c_str(), static_cast<char*>(nullptr));
    _exit(127);
  }
  close(pipes[1]);
  std::string output;
  char buffer[4096];
  while (true) {
    const ssize_t got = read(pipes[0], buffer, sizeof buffer);
    if (got > 0)
      output.append(buffer, static_cast<std::size_t>(got));
    else if (got == 0)
      break;
    else if (errno == EINTR)
      continue;
    else
      break;
  }
  close(pipes[0]);
  int status = 0;
  pid_t waited = -1;
  do {
    waited = waitpid(pid, &status, 0);
  } while (waited < 0 && errno == EINTR);
  if (waited < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
    return {};
  return parse_ctags(output);
}

}  // namespace codeit
