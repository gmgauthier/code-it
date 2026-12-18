/* SPDX-License-Identifier: Unlicense */

#include "text_file.hpp"

#include <cstdint>
#include <string>

namespace codeit {
namespace {

bool utf8_ok(std::string_view bytes)
{
  const auto* p = reinterpret_cast<const unsigned char*>(bytes.data());
  const auto* end = p + bytes.size();
  while (p < end) {
    const unsigned char lead = *p;
    if (lead <= 0x7F) {
      ++p;
      continue;
    }
    int need = 0;
    std::uint32_t cp = 0;
    if ((lead & 0xE0) == 0xC0) {
      if (lead < 0xC2)
        return false;
      need = 1;
      cp = lead & 0x1Fu;
    } else if ((lead & 0xF0) == 0xE0) {
      need = 2;
      cp = lead & 0x0Fu;
    } else if ((lead & 0xF8) == 0xF0) {
      if (lead > 0xF4)
        return false;
      need = 3;
      cp = lead & 0x07u;
    } else {
      return false;
    }
    ++p;
    if (end - p < need)
      return false;
    for (int i = 0; i < need; ++i) {
      if ((p[i] & 0xC0) != 0x80)
        return false;
      cp = (cp << 6) | (p[i] & 0x3Fu);
    }
    p += need;
    if (need == 2 && cp < 0x800)
      return false;
    if (need == 3 && cp < 0x10000)
      return false;
    if (cp >= 0xD800 && cp <= 0xDFFF)
      return false;
    if (cp > 0x10FFFF)
      return false;
  }
  return true;
}

std::string latin1_to_utf8(std::string_view bytes)
{
  std::string out;
  out.reserve(bytes.size());
  for (char ch : bytes) {
    const auto c = static_cast<unsigned char>(ch);
    if (c < 0x80) {
      out.push_back(static_cast<char>(c));
    } else {
      out.push_back(static_cast<char>(0xC0 | (c >> 6)));
      out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
  }
  return out;
}

bool is_atascii(std::string_view bytes)
{
  bool saw_eol = false;
  for (char ch : bytes) {
    const auto c = static_cast<unsigned char>(ch);
    if (c == 0x0A || c == 0x0D)
      return false;
    if (c == 0x9B)
      saw_eol = true;
  }
  return saw_eol;
}

std::string atascii_to_utf8(std::string_view bytes)
{
  std::string normalized;
  normalized.reserve(bytes.size());
  for (char ch : bytes) {
    const auto c = static_cast<unsigned char>(ch);
    normalized.push_back(static_cast<char>(c == 0x9B ? '\n' : c));
  }
  return latin1_to_utf8(normalized);
}

bool next_codepoint(const unsigned char*& p, const unsigned char* end, std::uint32_t& cp)
{
  if (p >= end)
    return false;
  const unsigned char lead = *p++;
  if (lead < 0x80) {
    cp = lead;
    return true;
  }
  int need = 0;
  if ((lead & 0xE0) == 0xC0) {
    need = 1;
    cp = lead & 0x1Fu;
  } else if ((lead & 0xF0) == 0xE0) {
    need = 2;
    cp = lead & 0x0Fu;
  } else if ((lead & 0xF8) == 0xF0) {
    need = 3;
    cp = lead & 0x07u;
  } else {
    return false;
  }
  if (end - p < need)
    return false;
  for (int i = 0; i < need; ++i) {
    if ((p[i] & 0xC0) != 0x80)
      return false;
    cp = (cp << 6) | (p[i] & 0x3Fu);
  }
  p += need;
  return true;
}

bool is_apple(std::string_view bytes)
{
  bool saw_eol = false;
  if (bytes.empty())
    return false;
  for (char ch : bytes) {
    const auto c = static_cast<unsigned char>(ch);
    if (c == 0x8D) {
      saw_eol = true;
      continue;
    }
    if (c < 0xA0 || c > 0xFE)
      return false;
  }
  return saw_eol;
}

bool is_petscii(std::string_view bytes)
{
  bool saw_upper = false;
  if (bytes.empty())
    return false;
  for (char ch : bytes) {
    const auto c = static_cast<unsigned char>(ch);
    const bool listing = c == 0x0D || (c >= 0x20 && c <= 0x5F) || (c >= 0xC1 && c <= 0xDA);
    if (!listing)
      return false;
    if (c >= 0xC1 && c <= 0xDA)
      saw_upper = true;
  }
  return saw_upper;
}

std::string petscii_to_utf8(std::string_view bytes)
{
  std::string out;
  out.reserve(bytes.size());
  for (char ch : bytes) {
    const auto c = static_cast<unsigned char>(ch);
    if (c == 0x0D)
      out.push_back('\n');
    else if (c >= 0x41 && c <= 0x5A)
      out.push_back(static_cast<char>('a' + (c - 0x41)));
    else if (c >= 0xC1 && c <= 0xDA)
      out.push_back(static_cast<char>('A' + (c - 0xC1)));
    else
      out.push_back(static_cast<char>(c));
  }
  return out;
}

std::string apple_to_utf8(std::string_view bytes)
{
  std::string out;
  out.reserve(bytes.size());
  for (char ch : bytes) {
    const auto c = static_cast<unsigned char>(ch);
    out.push_back(c == 0x8D ? '\n' : static_cast<char>(c & 0x7F));
  }
  return out;
}

bool append_atascii(std::string& out, std::string_view utf8)
{
  const auto* p = reinterpret_cast<const unsigned char*>(utf8.data());
  const auto* end = p + utf8.size();
  while (p < end) {
    std::uint32_t cp = 0;
    if (!next_codepoint(p, end, cp))
      return false;
    if (cp == '\r') {
      if (p < end && *p == '\n')
        ++p;
      out.push_back(static_cast<char>(0x9B));
      continue;
    }
    if (cp == '\n') {
      out.push_back(static_cast<char>(0x9B));
      continue;
    }
    if (cp > 255)
      return false;
    out.push_back(static_cast<char>(cp));
  }
  return true;
}

bool append_petscii(std::string& out, std::string_view utf8)
{
  const auto* p = reinterpret_cast<const unsigned char*>(utf8.data());
  const auto* end = p + utf8.size();
  while (p < end) {
    std::uint32_t cp = 0;
    if (!next_codepoint(p, end, cp))
      return false;
    if (cp == '\r') {
      if (p < end && *p == '\n')
        ++p;
      out.push_back(static_cast<char>(0x0D));
      continue;
    }
    if (cp == '\n') {
      out.push_back(static_cast<char>(0x0D));
      continue;
    }
    if (cp >= 'A' && cp <= 'Z') {
      out.push_back(static_cast<char>(0xC1 + (cp - 'A')));
      continue;
    }
    if (cp >= 'a' && cp <= 'z') {
      out.push_back(static_cast<char>(0x41 + (cp - 'a')));
      continue;
    }
    if (cp == 0x20 || (cp >= 0x21 && cp <= 0x40) || (cp >= 0x5B && cp <= 0x5F)) {
      out.push_back(static_cast<char>(cp));
      continue;
    }
    return false;
  }
  return true;
}

bool append_apple(std::string& out, std::string_view utf8)
{
  const auto* p = reinterpret_cast<const unsigned char*>(utf8.data());
  const auto* end = p + utf8.size();
  while (p < end) {
    std::uint32_t cp = 0;
    if (!next_codepoint(p, end, cp))
      return false;
    if (cp == '\r') {
      if (p < end && *p == '\n')
        ++p;
      out.push_back(static_cast<char>(0x8D));
      continue;
    }
    if (cp == '\n') {
      out.push_back(static_cast<char>(0x8D));
      continue;
    }
    if (cp < 0x20 || cp > 0x7E)
      return false;
    out.push_back(static_cast<char>(cp | 0x80));
  }
  return true;
}

bool append_latin1(std::string& out, std::string_view utf8)
{
  const auto* p = reinterpret_cast<const unsigned char*>(utf8.data());
  const auto* end = p + utf8.size();
  while (p < end) {
    const unsigned char lead = *p++;
    if (lead < 0x80) {
      out.push_back(static_cast<char>(lead));
      continue;
    }
    int need = 0;
    std::uint32_t cp = 0;
    if ((lead & 0xE0) == 0xC0) {
      need = 1;
      cp = lead & 0x1Fu;
    } else if ((lead & 0xF0) == 0xE0) {
      need = 2;
      cp = lead & 0x0Fu;
    } else if ((lead & 0xF8) == 0xF0) {
      need = 3;
      cp = lead & 0x07u;
    } else {
      return false;
    }
    if (end - p < need)
      return false;
    for (int i = 0; i < need; ++i) {
      if ((p[i] & 0xC0) != 0x80)
        return false;
      cp = (cp << 6) | (p[i] & 0x3Fu);
    }
    p += need;
    if (cp > 255)
      return false;
    out.push_back(static_cast<char>(cp));
  }
  return true;
}

LineEnding detect_ending(std::string_view text)
{
  int crlf = 0;
  int lf = 0;
  int cr = 0;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '\r') {
      if (i + 1 < text.size() && text[i + 1] == '\n') {
        ++crlf;
        ++i;
      } else {
        ++cr;
      }
    } else if (text[i] == '\n') {
      ++lf;
    }
  }
  if (crlf == 0 && lf == 0 && cr == 0)
    return LineEnding::Lf;
  if (crlf > lf && crlf > cr)
    return LineEnding::Crlf;
  if (lf > crlf && lf > cr)
    return LineEnding::Lf;
  if (cr > crlf && cr > lf)
    return LineEnding::Cr;
  if (crlf >= lf && crlf >= cr)
    return LineEnding::Crlf;
  if (lf >= cr)
    return LineEnding::Lf;
  return LineEnding::Cr;
}

}  // namespace

TextFile TextFile::from_bytes(std::string_view bytes)
{
  TextFile file;
  const bool marked = bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF &&
                      static_cast<unsigned char>(bytes[1]) == 0xBB &&
                      static_cast<unsigned char>(bytes[2]) == 0xBF;
  if (marked && utf8_ok(bytes.substr(3))) {
    file.bom = true;
    file.encoding = Encoding::Utf8;
    file.text = std::string(bytes.substr(3));
  } else if (utf8_ok(bytes)) {
    file.encoding = Encoding::Utf8;
    file.text = std::string(bytes);
  } else if (is_atascii(bytes)) {
    file.encoding = Encoding::Atascii;
    file.ending = LineEnding::Atari;
    file.text = atascii_to_utf8(bytes);
    return file;
  } else if (is_apple(bytes)) {
    file.encoding = Encoding::Apple;
    file.ending = LineEnding::Apple;
    file.text = apple_to_utf8(bytes);
    return file;
  } else if (is_petscii(bytes)) {
    file.encoding = Encoding::Petscii;
    file.ending = LineEnding::Petscii;
    file.text = petscii_to_utf8(bytes);
    return file;
  } else {
    file.encoding = Encoding::Latin1;
    file.text = latin1_to_utf8(bytes);
  }
  file.ending = detect_ending(file.text);
  return file;
}

bool TextFile::to_bytes(std::string& out) const
{
  std::string bytes;
  if (encoding == Encoding::Latin1) {
    if (!append_latin1(bytes, text))
      return false;
  } else if (encoding == Encoding::Atascii) {
    if (!append_atascii(bytes, text))
      return false;
  } else if (encoding == Encoding::Petscii) {
    if (!append_petscii(bytes, text))
      return false;
  } else if (encoding == Encoding::Apple) {
    if (!append_apple(bytes, text))
      return false;
  } else {
    if (bom)
      bytes.append("\xEF\xBB\xBF", 3);
    bytes.append(text);
  }
  out = std::move(bytes);
  return true;
}

}  // namespace codeit
