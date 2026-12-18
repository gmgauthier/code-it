/* SPDX-License-Identifier: Unlicense */

#include "tokens.hpp"

#include <cstdint>
#include <vector>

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

const char* apple_word(unsigned char token)
{
  static const char* const words[] = {
      "END",     "FOR",     "NEXT",   "DATA",    "INPUT",  "DEL",    "DIM",    "READ",   "GR",
      "TEXT",    "PR#",     "IN#",    "CALL",    "PLOT",   "HLIN",   "VLIN",   "HGR2",   "HGR",
      "HCOLOR=", "HPLOT",   "DRAW",   "XDRAW",   "HTAB",   "HOME",   "ROT=",   "SCALE=", "SHLOAD",
      "TRACE",   "NOTRACE", "NORMAL", "INVERSE", "FLASH",  "COLOR=", "POP",    "VTAB",   "HIMEM:",
      "LOMEM:",  "ONERR",   "RESUME", "RECALL",  "STORE",  "SPEED=", "LET",    "GOTO",   "RUN",
      "IF",      "RESTORE", "&",      "GOSUB",   "RETURN", "REM",    "STOP",   "ON",     "WAIT",
      "LOAD",    "SAVE",    "DEF",    "POKE",    "PRINT",  "CONT",   "LIST",   "CLEAR",  "GET",
      "NEW",     "TAB(",    "TO",     "FN",      "SPC(",   "THEN",   "AT",     "NOT",    "STEP",
      "+",       "-",       "*",      "/",       "^",      "AND",    "OR",     ">",      "=",
      "<",       "SGN",     "INT",    "ABS",     "USR",    "FRE",    "SCRN(",  "PDL",    "POS",
      "SQR",     "RND",     "LOG",    "EXP",     "COS",    "SIN",    "TAN",    "ATN",    "PEEK",
      "LEN",     "STR$",    "VAL",    "ASC",     "CHR$",   "LEFT$",  "RIGHT$", "MID$",
  };
  static_assert(sizeof(words) / sizeof(words[0]) == 0xEA - 0x80 + 1, "applesoft tokens");
  if (token < 0x80)
    return nullptr;
  const unsigned index = static_cast<unsigned>(token - 0x80);
  if (index >= sizeof(words) / sizeof(words[0]))
    return nullptr;
  return words[index];
}

bool push_apple_literal(std::string& body, unsigned char ch, bool raw)
{
  if (raw)
    ch = static_cast<unsigned char>(ch & 0x7F);
  if (ch >= 0x20 && ch <= 0x7E) {
    body.push_back(static_cast<char>(ch));
    return true;
  }
  return false;
}

bool emit_apple(std::string& body, unsigned char ch, CbmScan& scan)
{
  if (scan.remark)
    return push_apple_literal(body, ch, true);
  if (scan.quote) {
    if ((ch & 0x7F) == '"')
      scan.quote = false;
    return push_apple_literal(body, ch, true);
  }
  if (scan.data && ch != ':') {
    if (ch == '"') {
      scan.quote = true;
      body.push_back('"');
      return true;
    }
    return push_apple_literal(body, ch, false);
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
    return push_apple_literal(body, ch, false);
  const char* word = apple_word(ch);
  if (word == nullptr)
    return false;
  body += word;
  if (ch == 0xB2)
    scan.remark = true;
  else if (ch == 0x83)
    scan.data = true;
  return true;
}

bool apple_image(std::string_view bytes, std::string& out)
{
  if (bytes.size() < 2)
    return false;
  std::size_t pos = 0;
  std::string listing;
  bool have = false;
  std::uint16_t addr = 0;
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
      if (!emit_apple(body, ch, scan))
        return false;
    }
    if (!ended)
      return false;
    const auto length = static_cast<std::uint16_t>(i - pos);
    if (!have) {
      addr = static_cast<std::uint16_t>(next - length);
      have = true;
    }
    if (next != static_cast<std::uint16_t>(addr + length))
      return false;
    addr = next;
    listing += std::to_string(line);
    listing.push_back(' ');
    listing += body;
    listing.push_back('\n');
    pos = i;
  }
  return false;
}

bool detokenize_apple(std::string_view bytes, std::string& out)
{
  if (apple_image(bytes, out))
    return true;
  std::uint16_t length = 0;
  if (!read_u16(bytes, 0, length))
    return false;
  if (length != bytes.size() - 2)
    return false;
  return apple_image(bytes.substr(2), out);
}

const char* atari_statement(unsigned char token)
{
  static const char* const words[] = {
      "REM",      "DATA",    "INPUT",  "COLOR",    "LIST",   "ENTER",    "LET",    "IF",
      "FOR",      "NEXT",    "GOTO",   "GO TO",    "GOSUB",  "TRAP",     "BYE",    "CONT",
      "COM",      "CLOSE",   "CLR",    "DEG",      "DIM",    "END",      "NEW",    "OPEN",
      "LOAD",     "SAVE",    "STATUS", "NOTE",     "POINT",  "XIO",      "ON",     "POKE",
      "PRINT",    "RAD",     "READ",   "RESTORE",  "RETURN", "RUN",      "STOP",   "POP",
      "?",        "GET",     "PUT",    "GRAPHICS", "PLOT",   "POSITION", "DOS",    "DRAWTO",
      "SETCOLOR", "LOCATE",  "SOUND",  "LPRINT",   "CSAVE",  "CLOAD",    "",       "ERROR-",
      "DPOKE",    "MOVE",    "-MOVE",  "*F",       "REPEAT", "UNTIL",    "WHILE",  "WEND",
      "ELSE",     "ENDIF",   "BPUT",   "BGET",     "FILLTO", "DO",       "LOOP",   "EXIT",
      "DIR",      "LOCK",    "UNLOCK", "RENAME",   "DELETE", "PAUSE",    "TIME$=", "PROC",
      "EXEC",     "ENDPROC", "FCOLOR", "*L",       "--",     "RENUM",    "DEL",    "DUMP",
      "TRACE",    "TEXT",    "BLOAD",  "BRUN",     "GO#",    "#",        "*B",     "PAINT",
      "CLS",      "DSOUND",  "CIRCLE", "%PUT",     "%GET",
  };
  static_assert(sizeof(words) / sizeof(words[0]) == 101, "atari statements");
  if (token >= sizeof(words) / sizeof(words[0]))
    return nullptr;
  return words[token];
}

std::string format_bcd(const unsigned char* b)
{
  const bool neg = (b[0] & 0x80) != 0;
  const int exp = static_cast<int>(b[0] & 0x7F) - 64;
  int digits[10];
  bool any = false;
  for (int i = 0; i < 5; ++i) {
    digits[i * 2] = b[1 + i] >> 4;
    digits[i * 2 + 1] = b[1 + i] & 0x0F;
    if (digits[i * 2] != 0 || digits[i * 2 + 1] != 0)
      any = true;
    if (digits[i * 2] > 9 || digits[i * 2 + 1] > 9)
      return {};
  }
  if (!any)
    return "0";
  const int point = exp * 2;
  std::string raw;
  if (point <= 0) {
    raw = "0.";
    raw.append(static_cast<std::size_t>(-point), '0');
    for (int digit : digits)
      raw.push_back(static_cast<char>('0' + digit));
  } else if (point >= 10) {
    for (int digit : digits)
      raw.push_back(static_cast<char>('0' + digit));
    raw.append(static_cast<std::size_t>(point - 10), '0');
  } else {
    for (int i = 0; i < point; ++i)
      raw.push_back(static_cast<char>('0' + digits[i]));
    raw.push_back('.');
    for (int i = point; i < 10; ++i)
      raw.push_back(static_cast<char>('0' + digits[i]));
  }
  if (raw.find('.') != std::string::npos) {
    while (!raw.empty() && raw.back() == '0')
      raw.pop_back();
    if (!raw.empty() && raw.back() == '.')
      raw.pop_back();
  }
  std::size_t start = 0;
  if (raw.size() > 1 && raw[0] == '0' && raw[1] != '.')
    start = raw.find_first_not_of('0');
  if (start == std::string::npos)
    raw = "0";
  else if (start > 0)
    raw = raw.substr(start);
  if (neg && raw != "0")
    raw.insert(raw.begin(), '-');
  return raw;
}

bool atari_names(std::string_view bytes, std::size_t from, std::size_t to,
                 std::vector<std::string>& names)
{
  std::string cur;
  for (std::size_t i = from; i < to; ++i) {
    unsigned char ch = static_cast<unsigned char>(bytes[i]);
    if (ch == 0)
      return false;
    const bool last = (ch & 0x80) != 0;
    ch = static_cast<unsigned char>(ch & 0x7F);
    if (ch < 0x20 || ch > 0x7E)
      return false;
    cur.push_back(static_cast<char>(ch));
    if (last) {
      names.push_back(cur);
      cur.clear();
    }
  }
  return cur.empty();
}

void atari_gap(std::string& body)
{
  if (body.empty())
    return;
  const char prev = body.back();
  if (prev != ' ')
    body.push_back(' ');
}

bool atari_operand(std::string_view bytes, std::size_t& cursor, std::size_t stop,
                   const std::vector<std::string>& names, std::string& body)
{
  if (cursor >= stop)
    return false;
  const auto ch = static_cast<unsigned char>(bytes[cursor]);
  if (ch == 0x0E) {
    if (cursor + 7 > stop)
      return false;
    unsigned char fp[6];
    for (int i = 0; i < 6; ++i)
      fp[i] = static_cast<unsigned char>(bytes[cursor + 1 + i]);
    const std::string number = format_bcd(fp);
    if (number.empty())
      return false;
    atari_gap(body);
    body += number;
    cursor += 7;
    return true;
  }
  if (ch == 0x0F) {
    if (cursor + 2 > stop)
      return false;
    const auto len = static_cast<unsigned char>(bytes[cursor + 1]);
    if (cursor + 2 + len > stop)
      return false;
    body.push_back('"');
    for (unsigned i = 0; i < len; ++i) {
      auto lit = static_cast<unsigned char>(bytes[cursor + 2 + i]);
      lit = static_cast<unsigned char>(lit & 0x7F);
      if (lit < 0x20 || lit > 0x7E)
        return false;
      body.push_back(static_cast<char>(lit));
    }
    body.push_back('"');
    cursor += 2 + len;
    return true;
  }
  if (ch >= 0x80) {
    const unsigned index = ch - 0x80;
    if (index >= names.size())
      return false;
    atari_gap(body);
    body += names[index];
    cursor += 1;
    return true;
  }
  const char* text = nullptr;
  bool word = false;
  switch (ch) {
    case 0x12:
      text = ",";
      break;
    case 0x13:
      text = "$";
      break;
    case 0x14:
      text = ":";
      break;
    case 0x15:
      text = ";";
      break;
    case 0x16:
      text = "";
      break;
    case 0x17:
      text = "GOTO";
      word = true;
      break;
    case 0x18:
      text = "GOSUB";
      word = true;
      break;
    case 0x19:
      text = "TO";
      word = true;
      break;
    case 0x1A:
      text = "STEP";
      word = true;
      break;
    case 0x1B:
      text = "THEN";
      word = true;
      break;
    case 0x1C:
      text = "#";
      break;
    case 0x1D:
      text = "<=";
      word = true;
      break;
    case 0x1E:
      text = "<>";
      word = true;
      break;
    case 0x1F:
      text = ">=";
      word = true;
      break;
    case 0x20:
      text = "<";
      word = true;
      break;
    case 0x21:
      text = ">";
      word = true;
      break;
    case 0x22:
    case 0x2D:
    case 0x2E:
    case 0x34:
      text = "=";
      word = true;
      break;
    case 0x23:
      text = "^";
      word = true;
      break;
    case 0x24:
      text = "*";
      word = true;
      break;
    case 0x25:
    case 0x35:
      text = "+";
      word = ch != 0x35;
      break;
    case 0x26:
    case 0x36:
      text = "-";
      word = ch != 0x36;
      break;
    case 0x27:
      text = "/";
      word = true;
      break;
    case 0x28:
      text = "NOT";
      word = true;
      break;
    case 0x29:
      text = "OR";
      word = true;
      break;
    case 0x2A:
      text = "AND";
      word = true;
      break;
    case 0x2B:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
      text = "(";
      break;
    case 0x2C:
      text = ")";
      break;
    case 0x2F:
    case 0x32:
      text = ch == 0x2F ? "<=" : "<";
      word = true;
      break;
    case 0x30:
      text = "<>";
      word = true;
      break;
    case 0x31:
      text = ">=";
      word = true;
      break;
    case 0x33:
      text = ">";
      word = true;
      break;
    case 0x3C:
      text = ",";
      break;
    case 0x3D:
      text = "STR$";
      word = true;
      break;
    case 0x3E:
      text = "CHR$";
      word = true;
      break;
    case 0x3F:
      text = "USR";
      word = true;
      break;
    case 0x40:
      text = "ASC";
      word = true;
      break;
    case 0x41:
      text = "VAL";
      word = true;
      break;
    case 0x42:
      text = "LEN";
      word = true;
      break;
    case 0x43:
      text = "ADR";
      word = true;
      break;
    case 0x44:
      text = "ATN";
      word = true;
      break;
    case 0x45:
      text = "COS";
      word = true;
      break;
    case 0x46:
      text = "PEEK";
      word = true;
      break;
    case 0x47:
      text = "SIN";
      word = true;
      break;
    case 0x48:
      text = "RND";
      word = true;
      break;
    case 0x49:
      text = "FRE";
      word = true;
      break;
    case 0x4A:
      text = "EXP";
      word = true;
      break;
    case 0x4B:
      text = "LOG";
      word = true;
      break;
    case 0x4C:
      text = "CLOG";
      word = true;
      break;
    case 0x4D:
      text = "SQR";
      word = true;
      break;
    case 0x4E:
      text = "SGN";
      word = true;
      break;
    case 0x4F:
      text = "ABS";
      word = true;
      break;
    case 0x50:
      text = "INT";
      word = true;
      break;
    case 0x51:
      text = "PADDLE";
      word = true;
      break;
    case 0x52:
      text = "STICK";
      word = true;
      break;
    case 0x53:
      text = "PTRIG";
      word = true;
      break;
    case 0x54:
      text = "STRIG";
      word = true;
      break;
    default:
      return false;
  }
  if (word)
    atari_gap(body);
  body += text;
  if (word)
    body.push_back(' ');
  cursor += 1;
  return true;
}

bool atari_lines(std::string_view bytes, std::size_t from, std::size_t to,
                 const std::vector<std::string>& names, std::string& listing)
{
  std::size_t pos = from;
  while (pos + 3 <= to) {
    std::uint16_t line = 0;
    if (!read_u16(bytes, pos, line))
      return false;
    if (line >= 32768)
      break;
    const auto length = static_cast<unsigned char>(bytes[pos + 2]);
    if (length < 4 || pos + length > to)
      return false;
    std::size_t at = pos + 3;
    const std::size_t end = pos + length;
    std::string body;
    while (at < end) {
      const auto next_off = static_cast<unsigned char>(bytes[at]);
      if (next_off <= at - pos || next_off > length)
        return false;
      if (at + 1 >= end)
        return false;
      const auto token = static_cast<unsigned char>(bytes[at + 1]);
      const char* name = atari_statement(token);
      if (name == nullptr)
        return false;
      if (name[0] != '\0') {
        if (!body.empty() && body.back() != ' ' && body.back() != ':')
          body.push_back(' ');
        body += name;
      }
      std::size_t cursor = at + 2;
      const std::size_t stop = pos + next_off;
      if (token == 0 || token == 1) {
        if (stop == pos || static_cast<unsigned char>(bytes[stop - 1]) != 0x9B)
          return false;
        std::string text;
        for (std::size_t i = cursor; i + 1 < stop; ++i) {
          auto lit = static_cast<unsigned char>(bytes[i]);
          lit = static_cast<unsigned char>(lit & 0x7F);
          if (lit < 0x20 || lit > 0x7E)
            return false;
          text.push_back(static_cast<char>(lit));
        }
        if (!text.empty()) {
          body.push_back(' ');
          body += text;
        }
        cursor = stop;
      } else {
        if (name[0] != '\0' && cursor < stop)
          body.push_back(' ');
        while (cursor < stop) {
          if (!atari_operand(bytes, cursor, stop, names, body))
            return false;
        }
      }
      at = stop;
    }
    while (!body.empty() && body.back() == ' ')
      body.pop_back();
    listing += std::to_string(line);
    listing.push_back(' ');
    listing += body;
    listing.push_back('\n');
    pos += length;
  }
  return pos <= to;
}

bool detokenize_atari(std::string_view bytes, std::string& out)
{
  if (bytes.size() < 16)
    return false;
  if (static_cast<unsigned char>(bytes[0]) != 0 || static_cast<unsigned char>(bytes[1]) != 0)
    return false;
  std::uint16_t ptr[7];
  for (int i = 0; i < 7; ++i) {
    if (!read_u16(bytes, static_cast<std::size_t>(i * 2), ptr[i]))
      return false;
  }
  const std::uint16_t vntp = ptr[1];
  const std::uint16_t vntd = ptr[2];
  const std::uint16_t vvtp = ptr[3];
  const std::uint16_t stmt = ptr[4];
  const std::uint16_t starp = ptr[6];
  if (!(vntp <= vntd && vntd <= vvtp && vvtp <= stmt && stmt <= starp))
    return false;
  if ((vvtp - vntd) < 1)
    return false;
  if (((stmt - vvtp) % 8) != 0)
    return false;
  const auto file_off = [vntp](std::uint16_t p) {
    return static_cast<std::size_t>(14 + (p - vntp));
  };
  const std::size_t name_at = file_off(vntp);
  const std::size_t name_end = file_off(vntd);
  const std::size_t value_at = file_off(vvtp);
  const std::size_t stmt_at = file_off(stmt);
  const std::size_t end_at = file_off(starp);
  if (end_at != bytes.size() ||
      !(name_at <= name_end && name_end <= value_at && value_at <= stmt_at && stmt_at <= end_at))
    return false;
  std::vector<std::string> names;
  if (!atari_names(bytes, name_at, name_end, names))
    return false;
  if (names.size() != static_cast<std::size_t>(stmt - vvtp) / 8)
    return false;
  std::string listing;
  if (!atari_lines(bytes, stmt_at, end_at, names, listing))
    return false;
  out = std::move(listing);
  return true;
}

}  // namespace

bool token_kind(const std::string& path, TokenKind& kind)
{
  const std::string ext = extension_of(path);
  if (ext == ".prg") {
    kind = TokenKind::Cbm2;
    return true;
  }
  if (ext == ".apt") {
    kind = TokenKind::Applesoft;
    return true;
  }
  if (ext == ".abt") {
    kind = TokenKind::Atari;
    return true;
  }
  if (ext == ".tbt") {
    kind = TokenKind::Turbo;
    return true;
  }
  return false;
}

bool detokenize(TokenKind kind, std::string_view bytes, std::string& listing)
{
  if (kind == TokenKind::Cbm2)
    return detokenize_cbm(bytes, listing);
  if (kind == TokenKind::Applesoft)
    return detokenize_apple(bytes, listing);
  if (kind == TokenKind::Atari || kind == TokenKind::Turbo)
    return detokenize_atari(bytes, listing);
  return false;
}

}  // namespace codeit
