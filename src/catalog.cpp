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

void add_name(Catalog& catalog, const std::string& name)
{
  if (name.empty())
    return;
  CatalogEntry entry;
  entry.name = name;
  catalog.entries.push_back(std::move(entry));
}

bool read_le16(const std::string& bytes, std::size_t i, std::uint16_t& out)
{
  if (!in_range(i, 2, bytes.size()))
    return false;
  out = static_cast<std::uint16_t>(at(bytes, i) | (at(bytes, i + 1) << 8));
  return true;
}

std::string trimmed_field(const std::string& bytes, std::size_t pos, std::size_t n)
{
  std::string text;
  if (!in_range(pos, n, bytes.size()))
    return text;
  text.reserve(n);
  for (std::size_t i = 0; i < n; ++i) {
    unsigned char c = static_cast<unsigned char>(at(bytes, pos + i) & 0x7F);
    if (c < 0x20 || c >= 0x7F)
      c = '?';
    text.push_back(static_cast<char>(c));
  }
  while (!text.empty() && text.back() == ' ')
    text.pop_back();
  return text;
}

/* DOS 2 keeps the directory in sectors 361 through 368.
 * A 256-byte ATR still stores sectors 1 through 3 as 128 bytes. */
bool atr_sector(int sector, int secsize, std::size_t image_len, std::size_t& off, std::size_t& len)
{
  if (sector < 1)
    return false;
  if (secsize == 128 || sector <= 3) {
    off = static_cast<std::size_t>(sector - 1) * 128;
    len = 128;
  } else {
    off = 384 + static_cast<std::size_t>(sector - 4) * 256;
    len = 256;
  }
  return in_range(off, len, image_len);
}

Catalog read_atr(const std::string& bytes)
{
  Catalog catalog;
  std::uint16_t magic = 0;
  std::uint16_t secsize = 0;
  if (!read_le16(bytes, 0, magic) || magic != 0x0296 || !read_le16(bytes, 4, secsize))
    return catalog;
  if (secsize != 128 && secsize != 256)
    return catalog;
  catalog.kind = CatalogKind::Atr;
  const std::string image = bytes.substr(16);
  for (int sector = 361; sector <= 368; ++sector) {
    std::size_t off = 0;
    std::size_t len = 0;
    if (!atr_sector(sector, secsize, image.size(), off, len))
      break;
    for (std::size_t entry = 0; entry + 16 <= len; entry += 16) {
      const unsigned char flag = at(image, off + entry);
      if ((flag & 0x80) != 0 || (flag & 0x40) == 0)
        continue;
      const std::string base = trimmed_field(image, off + entry + 5, 8);
      const std::string ext = trimmed_field(image, off + entry + 13, 3);
      if (ext.empty())
        add_name(catalog, base);
      else
        add_name(catalog, base + "." + ext);
    }
  }
  return catalog;
}

int d64_sectors(int track)
{
  if (track >= 1 && track <= 17)
    return 21;
  if (track >= 18 && track <= 24)
    return 19;
  if (track >= 25 && track <= 30)
    return 18;
  if (track >= 31 && track <= 40)
    return 17;
  return 0;
}

std::size_t d64_offset(int track, int sector)
{
  std::size_t off = 0;
  for (int t = 1; t < track; ++t)
    off += static_cast<std::size_t>(d64_sectors(t)) * 256;
  return off + static_cast<std::size_t>(sector) * 256;
}

std::string petscii_name(const std::string& bytes, std::size_t pos)
{
  std::string name;
  if (!in_range(pos, 16, bytes.size()))
    return name;
  for (int i = 0; i < 16; ++i) {
    const unsigned char c = at(bytes, pos + static_cast<std::size_t>(i));
    if (c == 0xA0 || c == 0)
      break;
    if (c >= 0xC1 && c <= 0xDA)
      name.push_back(static_cast<char>(c - 0xC1 + 'a'));
    else if (c >= 0x20 && c <= 0x5F)
      name.push_back(static_cast<char>(c));
    else
      name.push_back('?');
  }
  while (!name.empty() && name.back() == ' ')
    name.pop_back();
  return name;
}

Catalog read_d64(const std::string& bytes)
{
  Catalog catalog;
  if (bytes.size() != 174848 && bytes.size() != 196608)
    return catalog;
  catalog.kind = CatalogKind::D64;
  int track = 18;
  int sector = 1;
  for (int guard = 0; track != 0 && guard < 256; ++guard) {
    const std::size_t off = d64_offset(track, sector);
    if (!in_range(off, 256, bytes.size()))
      break;
    const int next_track = at(bytes, off);
    const int next_sector = at(bytes, off + 1);
    for (int entry = 0; entry < 8; ++entry) {
      const std::size_t at_entry = off + static_cast<std::size_t>(entry) * 32;
      if ((at(bytes, at_entry + 2) & 0x0F) == 0)
        continue;
      add_name(catalog, petscii_name(bytes, at_entry + 5));
    }
    track = next_track;
    sector = next_sector;
  }
  return catalog;
}

std::size_t dsk_offset(int track, int sector)
{
  return (static_cast<std::size_t>(track) * 16 + static_cast<std::size_t>(sector)) * 256;
}

std::string apple_name(const std::string& bytes, std::size_t pos)
{
  std::string name;
  if (!in_range(pos, 30, bytes.size()))
    return name;
  for (int i = 0; i < 30; ++i) {
    unsigned char c =
        static_cast<unsigned char>(at(bytes, pos + static_cast<std::size_t>(i)) & 0x7F);
    if (c == 0)
      break;
    if (c < 0x20 || c >= 0x7F)
      c = '?';
    name.push_back(static_cast<char>(c));
  }
  while (!name.empty() && name.back() == ' ')
    name.pop_back();
  return name;
}

Catalog read_dsk(const std::string& bytes)
{
  Catalog catalog;
  if (bytes.size() != 143360)
    return catalog;
  catalog.kind = CatalogKind::Dsk;
  const std::size_t vtoc = dsk_offset(17, 0);
  if (!in_range(vtoc, 256, bytes.size()))
    return catalog;
  int track = at(bytes, vtoc + 1);
  int sector = at(bytes, vtoc + 2);
  for (int guard = 0; track != 0 && guard < 64; ++guard) {
    const std::size_t off = dsk_offset(track, sector);
    if (!in_range(off, 256, bytes.size()))
      break;
    const int next_track = at(bytes, off + 1);
    const int next_sector = at(bytes, off + 2);
    for (int entry = 0; entry < 7; ++entry) {
      const std::size_t at_entry = off + 0x0B + static_cast<std::size_t>(entry) * 35;
      const unsigned char file_track = at(bytes, at_entry);
      if (file_track == 0 || file_track == 0xFF)
        continue;
      add_name(catalog, apple_name(bytes, at_entry + 3));
    }
    track = next_track;
    sector = next_sector;
  }
  return catalog;
}

std::string lower_ext(const std::string& path)
{
  const auto slash = path.find_last_of('/');
  const std::string base = slash == std::string::npos ? path : path.substr(slash + 1);
  const auto dot = base.rfind('.');
  if (dot == std::string::npos || dot + 1 >= base.size())
    return {};
  std::string ext = base.substr(dot + 1);
  for (char& c : ext) {
    if (c >= 'A' && c <= 'Z')
      c = static_cast<char>(c - 'A' + 'a');
  }
  return ext;
}

}  // namespace

Catalog read_catalog(const std::string& path, const std::string& bytes)
{
  if (bytes.size() > kCatalogMax)
    return {};
  const std::string ext = lower_ext(path);
  if (ext == "atr")
    return read_atr(bytes);
  if (ext == "d64")
    return read_d64(bytes);
  if (ext == "dsk")
    return read_dsk(bytes);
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
  const bool names = catalog.kind == CatalogKind::Atr || catalog.kind == CatalogKind::D64 ||
                     catalog.kind == CatalogKind::Dsk;
  if (catalog.entries.empty())
    return names ? "No names." : "No resources.";
  if (catalog.entries.size() == 1)
    return names ? "1 name." : "1 resource.";
  return std::to_string(catalog.entries.size()) + (names ? " names." : " resources.");
}

}  // namespace codeit
