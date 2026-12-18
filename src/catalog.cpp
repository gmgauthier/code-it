/* SPDX-License-Identifier: Unlicense */

#include "catalog.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>

namespace codeit {
namespace {

constexpr char32_t kMacRoman[] = {
    0x00C4, 0x00C5, 0x00C7, 0x00C9, 0x00D1, 0x00D6, 0x00DC, 0x00E1, 0x00E0, 0x00E2, 0x00E4, 0x00E3,
    0x00E5, 0x00E7, 0x00E9, 0x00E8, 0x00EA, 0x00EB, 0x00ED, 0x00EC, 0x00EE, 0x00EF, 0x00F1, 0x00F3,
    0x00F2, 0x00F4, 0x00F6, 0x00F5, 0x00FA, 0x00F9, 0x00FB, 0x00FC, 0x2020, 0x00B0, 0x00A2, 0x00A3,
    0x00A7, 0x2022, 0x00B6, 0x00DF, 0x00AE, 0x00A9, 0x2122, 0x00B4, 0x00A8, 0x2260, 0x00C6, 0x00D8,
    0x221E, 0x00B1, 0x2264, 0x2265, 0x00A5, 0x00B5, 0x2202, 0x2211, 0x220F, 0x03C0, 0x222B, 0x00AA,
    0x00BA, 0x03A9, 0x00E6, 0x00F8, 0x00BF, 0x00A1, 0x00AC, 0x221A, 0x0192, 0x2248, 0x2206, 0x00AB,
    0x00BB, 0x2026, 0x00A0, 0x00C0, 0x00C3, 0x00D5, 0x0152, 0x0153, 0x2013, 0x2014, 0x201C, 0x201D,
    0x2018, 0x2019, 0x00F7, 0x25CA, 0x00FF, 0x0178, 0x2044, 0x20AC, 0x2039, 0x203A, 0xFB01, 0xFB02,
    0x2021, 0x00B7, 0x201A, 0x201E, 0x2030, 0x00C2, 0x00CA, 0x00C1, 0x00CB, 0x00C8, 0x00CD, 0x00CE,
    0x00CF, 0x00CC, 0x00D3, 0x00D4, 0xF8FF, 0x00D2, 0x00DA, 0x00DB, 0x00D9, 0x0131, 0x02C6, 0x02DC,
    0x00AF, 0x02D8, 0x02D9, 0x02DA, 0x00B8, 0x02DD, 0x02DB, 0x02C7,
};

static_assert(sizeof(kMacRoman) / sizeof(kMacRoman[0]) == 128, "MacRoman");

bool in_range(std::size_t at, std::size_t n, std::size_t len)
{
  return n <= len && at <= len - n;
}

unsigned char at(const std::string& bytes, std::size_t i)
{
  return static_cast<unsigned char>(bytes[i]);
}

bool read_be16(const std::string& bytes, std::size_t i, std::uint16_t& out)
{
  if (!in_range(i, 2, bytes.size()))
    return false;
  out = static_cast<std::uint16_t>((at(bytes, i) << 8) | at(bytes, i + 1));
  return true;
}

bool read_be32(const std::string& bytes, std::size_t i, std::uint32_t& out)
{
  if (!in_range(i, 4, bytes.size()))
    return false;
  out = (std::uint32_t(at(bytes, i)) << 24) | (std::uint32_t(at(bytes, i + 1)) << 16) |
        (std::uint32_t(at(bytes, i + 2)) << 8) | at(bytes, i + 3);
  return true;
}

std::size_t pad128(std::size_t n)
{
  return (n + 127) & ~std::size_t{127};
}

std::uint16_t macbinary_crc(const std::string& bytes)
{
  std::uint16_t crc = 0;
  const std::size_t n = bytes.size() < 124 ? bytes.size() : 124;
  for (std::size_t i = 0; i < n; ++i) {
    crc = static_cast<std::uint16_t>(crc ^ (std::uint16_t(at(bytes, i)) << 8));
    for (int bit = 0; bit < 8; ++bit) {
      if ((crc & 0x8000) != 0)
        crc = static_cast<std::uint16_t>((crc << 1) ^ 0x1021);
      else
        crc = static_cast<std::uint16_t>(crc << 1);
    }
  }
  return crc;
}

void append_utf8(std::string& out, char32_t cp)
{
  if (cp < 0x80) {
    out.push_back(static_cast<char>(cp));
  } else if (cp < 0x800) {
    out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else {
    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

void append_macroman(std::string& out, unsigned char c)
{
  if (c >= 0x20 && c < 0x7F) {
    out.push_back(static_cast<char>(c));
    return;
  }
  if (c < 0x80)
    return;
  append_utf8(out, kMacRoman[c - 0x80]);
}

std::string macroman_name(const std::string& bytes, std::size_t i, std::size_t n)
{
  std::string name;
  if (!in_range(i, n, bytes.size()))
    return name;
  name.reserve(n);
  for (std::size_t k = 0; k < n; ++k)
    append_macroman(name, at(bytes, i + k));
  return name;
}

std::string type_text(const std::string& bytes, std::size_t i)
{
  std::string type = "????";
  if (!in_range(i, 4, bytes.size()))
    return type;
  type.clear();
  for (int k = 0; k < 4; ++k) {
    const unsigned char c = at(bytes, i + static_cast<std::size_t>(k));
    type.push_back(c >= 0x20 && c < 0x7F ? static_cast<char>(c) : '?');
  }
  while (!type.empty() && type.back() == ' ')
    type.pop_back();
  if (type.empty())
    type = "????";
  return type;
}

std::string resource_label(const std::string& type, int id, const std::string& name)
{
  std::string label = type;
  label.push_back(' ');
  label += std::to_string(id);
  if (!name.empty()) {
    label.push_back(' ');
    label += name;
  }
  return label;
}

/* The resource map holds the type, the id, and the name.
 * Resource bytes stay unread. */
void read_resources(const std::string& fork, std::vector<CatalogEntry>& entries)
{
  if (fork.size() < 16)
    return;
  std::uint32_t map_off = 0;
  std::uint32_t map_len = 0;
  if (!read_be32(fork, 4, map_off) || !read_be32(fork, 12, map_len))
    return;
  if (map_len < 28 || map_off > fork.size() || map_len > fork.size() - map_off)
    return;
  const std::size_t map = map_off;
  std::uint16_t type_list_off = 0;
  std::uint16_t name_list_off = 0;
  if (!read_be16(fork, map + 24, type_list_off) || !read_be16(fork, map + 26, name_list_off))
    return;
  if (type_list_off > map_len || name_list_off > map_len)
    return;
  const std::size_t type_list = map + type_list_off;
  std::uint16_t types_minus = 0;
  if (!read_be16(fork, type_list, types_minus))
    return;
  const std::size_t types = static_cast<std::size_t>(types_minus) + 1;
  if (types > 4096)
    return;
  for (std::size_t t = 0; t < types; ++t) {
    const std::size_t type_at = type_list + 2 + t * 8;
    std::uint16_t count_minus = 0;
    std::uint16_t ref_off = 0;
    if (!read_be16(fork, type_at + 4, count_minus) || !read_be16(fork, type_at + 6, ref_off))
      return;
    const std::string type = type_text(fork, type_at);
    const std::size_t count = static_cast<std::size_t>(count_minus) + 1;
    if (count > 65535)
      return;
    for (std::size_t r = 0; r < count; ++r) {
      const std::size_t ref = type_list + ref_off + r * 12;
      std::uint16_t id_bits = 0;
      std::uint16_t name_off = 0;
      if (!read_be16(fork, ref, id_bits) || !read_be16(fork, ref + 2, name_off))
        return;
      const int id = static_cast<std::int16_t>(id_bits);
      std::string name;
      if (name_off != 0xFFFF) {
        const std::size_t name_at = map + name_list_off + name_off;
        if (name_at < fork.size()) {
          const std::size_t n = at(fork, name_at);
          name = macroman_name(fork, name_at + 1, n);
        }
      }
      CatalogEntry entry;
      entry.name = resource_label(type, id, name);
      entries.push_back(std::move(entry));
    }
  }
}

bool macbinary_header(const std::string& bytes, std::uint32_t& data_len, std::uint32_t& res_len)
{
  if (bytes.size() < 128 || at(bytes, 0) != 0)
    return false;
  const unsigned name_len = at(bytes, 1);
  if (name_len < 1 || name_len > 63)
    return false;
  for (unsigned i = 0; i < name_len; ++i) {
    const unsigned char c = at(bytes, 2 + i);
    if (c < 0x20 || c > 0x7E)
      return false;
  }
  for (unsigned i = name_len; i < 63; ++i) {
    if (at(bytes, 2 + i) != 0)
      return false;
  }
  if (at(bytes, 74) != 0 || at(bytes, 82) != 0)
    return false;
  if (!read_be32(bytes, 83, data_len) || !read_be32(bytes, 87, res_len))
    return false;
  if (data_len > kCatalogMax || res_len > kCatalogMax)
    return false;
  const std::size_t need = 128 + pad128(data_len) + pad128(res_len);
  if (bytes.size() < need)
    return false;
  const unsigned version = at(bytes, 122);
  if (version == 129) {
    if (bytes.size() > need + 128)
      return false;
    std::uint16_t stored = 0;
    if (!read_be16(bytes, 124, stored))
      return false;
    return stored == macbinary_crc(bytes);
  }
  if (version == 0)
    return bytes.size() == need && (data_len != 0 || res_len != 0);
  return false;
}

Catalog read_macbinary(const std::string& bytes)
{
  Catalog catalog;
  std::uint32_t data_len = 0;
  std::uint32_t res_len = 0;
  if (!macbinary_header(bytes, data_len, res_len))
    return catalog;
  catalog.kind = CatalogKind::MacBinary;
  if (res_len == 0)
    return catalog;
  const std::size_t res_at = 128 + pad128(data_len);
  if (!in_range(res_at, res_len, bytes.size()))
    return catalog;
  read_resources(bytes.substr(res_at, res_len), catalog.entries);
  return catalog;
}

}  // namespace

Catalog read_catalog(const std::string& path, const std::string& bytes)
{
  (void)path;
  if (bytes.size() > kCatalogMax)
    return {};
  return read_macbinary(bytes);
}

Catalog read_catalog_file(const std::string& path)
{
  std::error_code ec;
  const auto n = std::filesystem::file_size(path, ec);
  if (ec || n > kCatalogMax)
    return {};
  std::ifstream in(path, std::ios::binary);
  if (!in)
    return {};
  std::string bytes(static_cast<std::size_t>(n), '\0');
  if (n > 0)
    in.read(bytes.data(), static_cast<std::streamsize>(n));
  if (!in)
    return {};
  return read_catalog(path, bytes);
}

std::string catalog_status(const Catalog& catalog)
{
  if (catalog.kind == CatalogKind::None)
    return {};
  if (catalog.entries.empty())
    return "No resources.";
  if (catalog.entries.size() == 1)
    return "1 resource.";
  return std::to_string(catalog.entries.size()) + " resources.";
}

}  // namespace codeit
