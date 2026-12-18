/* SPDX-License-Identifier: Unlicense */

#include "tokens.hpp"

#include <cstdint>

namespace codeit {
namespace {

std::string extension_of(const std::string& path)
{
  const auto slash = path.find_last_of('/');
  const std::string base = slash == std::string::npos ? path : path.substr(slash + 1);
  const auto dot = base.find_last_of('.');
  if (dot == std::string::npos || dot == 0)
    return {};
  return base.substr(dot);
}

bool read_u16(std::string_view bytes, std::size_t at, std::uint16_t& out)
{
  if (at + 2 > bytes.size())
    return false;
  const auto lo = static_cast<unsigned char>(bytes[at]);
  const auto hi = static_cast<unsigned char>(bytes[at + 1]);
  out = static_cast<std::uint16_t>(lo | (hi << 8));
  return true;
}

const char* cbm_word(unsigned char token)
{
  static const char* const words[] = {
      "END",  "FOR",    "NEXT",    "DATA",   "INPUT#", "INPUT", "DIM",  "READ", "LET",  "GOTO",
      "RUN",  "IF",     "RESTORE", "GOSUB",  "RETURN", "REM",   "STOP", "ON",   "WAIT", "LOAD",
      "SAVE", "VERIFY", "DEF",     "POKE",   "PRINT#", "PRINT", "CONT", "LIST", "CLR",  "CMD",
      "SYS",  "OPEN",   "CLOSE",   "GET",    "NEW",    "TAB(",  "TO",   "FN",   "SPC(", "THEN",
      "NOT",  "STEP",   "+",       "-",      "*",      "/",     "^",    "AND",  "OR",   ">",
      "=",    "<",      "SGN",     "INT",    "ABS",    "USR",   "FRE",  "POS",  "SQR",  "RND",
      "LOG",  "EXP",    "COS",     "SIN",    "TAN",    "ATN",   "PEEK", "LEN",  "STR$", "VAL",
      "ASC",  "CHR$",   "LEFT$",   "RIGHT$", "MID$",   "GO",
  };
  static_assert(sizeof(words) / sizeof(words[0]) == 0xCB - 0x80 + 1, "cbm tokens");
  if (token == 0xFF)
    return "PI";
  if (token < 0x80)
    return nullptr;
  const unsigned index = static_cast<unsigned>(token - 0x80);
  if (index >= sizeof(words) / sizeof(words[0]))
    return nullptr;
  return words[index];
}

bool push_cbm_literal(std::string& body, unsigned char ch)
{
  if (ch >= 0x20 && ch <= 0x7E) {
    body.push_back(static_cast<char>(ch));
    return true;
  }
  if (ch == 0xA0) {
    body.push_back(' ');
    return true;
  }
  if (ch >= 0xC1 && ch <= 0xDA) {
    body.push_back(static_cast<char>('A' + (ch - 0xC1)));
    return true;
  }
  return false;
}

struct CbmScan {
  bool remark = false;
  bool data = false;
  bool quote = false;
};

bool emit_cbm(std::string& body, unsigned char ch, CbmScan& scan)
{
  if (scan.remark)
    return push_cbm_literal(body, ch);
  if (scan.quote) {
    if (ch == '"')
      scan.quote = false;
    return push_cbm_literal(body, ch);
  }
  if (scan.data && ch != ':') {
    if (ch == '"') {
      scan.quote = true;
      body.push_back('"');
      return true;
    }
    return push_cbm_literal(body, ch);
  }
  if (ch == ':') {
    scan.data = false;
    body.push_back(':');
    return true;
  }
  if (ch == '"') {
    scan.quote = true;
    body.push_back('"');
    return true;
  }
  if (ch < 0x80)
    return push_cbm_literal(body, ch);
  const char* word = cbm_word(ch);
  if (word == nullptr)
    return false;
  body += word;
  if (ch == 0x8F)
    scan.remark = true;
  else if (ch == 0x83)
    scan.data = true;
  return true;
}

bool detokenize_cbm(std::string_view bytes, std::string& out)
{
  if (bytes.size() < 2)
    return false;
  std::uint16_t load = 0;
  if (!read_u16(bytes, 0, load))
    return false;
  std::size_t pos = 2;
  std::string listing;
  while (pos + 2 <= bytes.size()) {
    std::uint16_t next = 0;
    if (!read_u16(bytes, pos, next))
      return false;
    if (next == 0) {
      if (pos + 2 != bytes.size())
        return false;
      out = std::move(listing);
      return true;
    }
    if (pos + 4 > bytes.size())
      return false;
    std::uint16_t line = 0;
    if (!read_u16(bytes, pos + 2, line))
      return false;
    if (line > 63999)
      return false;
    std::size_t i = pos + 4;
    std::string body;
    CbmScan scan;
    bool ended = false;
    while (i < bytes.size()) {
      const auto ch = static_cast<unsigned char>(bytes[i++]);
      if (ch == 0) {
        ended = true;
        break;
      }
      if (!emit_cbm(body, ch, scan))
        return false;
    }
    if (!ended)
      return false;
    const auto next_addr = static_cast<std::uint16_t>(load + static_cast<std::uint16_t>(i - 2));
    if (next != next_addr)
      return false;
    listing += std::to_string(line);
    listing.push_back(' ');
    listing += body;
    listing.push_back('\n');
    pos = i;
  }
  return false;
}

}  // namespace

bool token_kind(const std::string& path, TokenKind& kind)
{
  if (extension_of(path) != ".prg")
    return false;
  kind = TokenKind::Cbm2;
  return true;
}

bool detokenize(TokenKind kind, std::string_view bytes, std::string& listing)
{
  if (kind == TokenKind::Cbm2)
    return detokenize_cbm(bytes, listing);
  return false;
}

}  // namespace codeit
