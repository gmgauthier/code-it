/* SPDX-License-Identifier: Unlicense */

#include "catalog.hpp"
#include "check.hpp"

#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

void append_be16(std::string& out, unsigned value)
{
  out.push_back(static_cast<char>((value >> 8) & 0xFF));
  out.push_back(static_cast<char>(value & 0xFF));
}

void append_be32(std::string& out, unsigned value)
{
  out.push_back(static_cast<char>((value >> 24) & 0xFF));
  out.push_back(static_cast<char>((value >> 16) & 0xFF));
  out.push_back(static_cast<char>((value >> 8) & 0xFF));
  out.push_back(static_cast<char>(value & 0xFF));
}

std::uint16_t macbinary_crc(const std::string& bytes)
{
  std::uint16_t crc = 0;
  const std::size_t n = bytes.size() < 124 ? bytes.size() : 124;
  for (std::size_t i = 0; i < n; ++i) {
    const auto byte = static_cast<unsigned char>(bytes[i]);
    crc = static_cast<std::uint16_t>(crc ^ (std::uint16_t(byte) << 8));
    for (int bit = 0; bit < 8; ++bit) {
      if ((crc & 0x8000) != 0)
        crc = static_cast<std::uint16_t>((crc << 1) ^ 0x1021);
      else
        crc = static_cast<std::uint16_t>(crc << 1);
    }
  }
  return crc;
}

struct Item {
  std::string type;
  int id = 0;
  std::string name;
  std::string data;
};

std::string resource_fork(const std::vector<Item>& items)
{
  struct Group {
    std::string type;
    std::vector<Item> items;
  };
  std::vector<Group> groups;
  for (const auto& item : items) {
    Group* found = nullptr;
    for (auto& group : groups) {
      if (group.type == item.type)
        found = &group;
    }
    if (found == nullptr) {
      groups.push_back(Group{item.type, {}});
      found = &groups.back();
    }
    found->items.push_back(item);
  }

  std::string data;
  std::vector<std::vector<unsigned>> data_off;
  for (const auto& group : groups) {
    data_off.emplace_back();
    for (const auto& item : group.items) {
      data_off.back().push_back(static_cast<unsigned>(data.size()));
      append_be32(data, static_cast<unsigned>(item.data.size()));
      data += item.data;
    }
  }

  std::string names;
  struct Ref {
    int id;
    unsigned name_off;
    unsigned data_off;
  };
  std::vector<std::vector<Ref>> refs;
  for (std::size_t g = 0; g < groups.size(); ++g) {
    refs.emplace_back();
    for (std::size_t i = 0; i < groups[g].items.size(); ++i) {
      const auto& item = groups[g].items[i];
      Ref ref;
      ref.id = item.id;
      ref.data_off = data_off[g][i];
      if (item.name.empty()) {
        ref.name_off = 0xFFFF;
      } else {
        ref.name_off = static_cast<unsigned>(names.size());
        names.push_back(static_cast<char>(item.name.size()));
        names += item.name;
      }
      refs.back().push_back(ref);
    }
  }

  std::string type_list;
  append_be16(type_list, static_cast<unsigned>(groups.size() - 1));
  unsigned ref_at = static_cast<unsigned>(2 + groups.size() * 8);
  for (const auto& group : groups) {
    std::string type = group.type;
    type.resize(4, ' ');
    type_list += type.substr(0, 4);
    append_be16(type_list, static_cast<unsigned>(group.items.size() - 1));
    append_be16(type_list, ref_at);
    ref_at += static_cast<unsigned>(12 * group.items.size());
  }

  std::string ref_blob;
  for (const auto& group_refs : refs) {
    for (const auto& ref : group_refs) {
      append_be16(ref_blob, static_cast<unsigned>(ref.id));
      append_be16(ref_blob, ref.name_off);
      ref_blob.push_back(0);
      ref_blob.push_back(static_cast<char>((ref.data_off >> 16) & 0xFF));
      ref_blob.push_back(static_cast<char>((ref.data_off >> 8) & 0xFF));
      ref_blob.push_back(static_cast<char>(ref.data_off & 0xFF));
      append_be32(ref_blob, 0);
    }
  }

  const unsigned name_at = static_cast<unsigned>(28 + type_list.size() + ref_blob.size());
  std::string body(8, '\0');
  append_be16(body, 28);
  append_be16(body, name_at);
  body += type_list;
  body += ref_blob;
  body += names;

  std::string header;
  append_be32(header, 16);
  append_be32(header, static_cast<unsigned>(16 + data.size()));
  append_be32(header, static_cast<unsigned>(data.size()));
  append_be32(header, static_cast<unsigned>(16 + body.size()));
  return header + data + header + body;
}

std::size_t pad128(std::size_t n)
{
  return (n + 127) & ~std::size_t{127};
}

std::string macbinary(const std::string& filename, const std::string& data_fork,
                      const std::string& resources, int version)
{
  std::string header(128, '\0');
  header[1] = static_cast<char>(filename.size());
  header.replace(2, filename.size(), filename);
  header.replace(65, 4, "TEXT");
  header.replace(69, 4, "MACA");
  auto put32 = [&header](std::size_t at, unsigned value) {
    header[at] = static_cast<char>((value >> 24) & 0xFF);
    header[at + 1] = static_cast<char>((value >> 16) & 0xFF);
    header[at + 2] = static_cast<char>((value >> 8) & 0xFF);
    header[at + 3] = static_cast<char>(value & 0xFF);
  };
  put32(83, static_cast<unsigned>(data_fork.size()));
  put32(87, static_cast<unsigned>(resources.size()));
  header[122] = static_cast<char>(version);
  if (version == 129)
    header[123] = static_cast<char>(129);
  if (version == 129) {
    const auto crc = macbinary_crc(header);
    header[124] = static_cast<char>((crc >> 8) & 0xFF);
    header[125] = static_cast<char>(crc & 0xFF);
  }
  std::string file = header;
  file += data_fork;
  file.append(pad128(data_fork.size()) - data_fork.size(), '\0');
  file += resources;
  file.append(pad128(resources.size()) - resources.size(), '\0');
  return file;
}

std::string atr_disk(int secsize, const std::vector<std::string>& rows)
{
  const std::size_t image_end =
      secsize == 128 ? 368 * 128 : 384 + static_cast<std::size_t>(365) * 256;
  std::string image(image_end, '\0');
  const std::size_t dir = secsize == 128 ? 360 * 128 : 384 + static_cast<std::size_t>(357) * 256;
  std::size_t slot = 0;
  for (const auto& row : rows) {
    const auto mark = row.find(' ');
    const auto dot = row.find('.');
    const unsigned char flag = static_cast<unsigned char>(std::stoi(row.substr(0, mark)));
    const std::string base = row.substr(mark + 1, dot - mark - 1);
    const std::string ext = row.substr(dot + 1);
    const std::size_t ent = dir + slot * 16;
    image[ent] = static_cast<char>(flag);
    for (std::size_t i = 0; i < 8; ++i)
      image[ent + 5 + i] = i < base.size() ? base[i] : ' ';
    for (std::size_t i = 0; i < 3; ++i)
      image[ent + 13 + i] = i < ext.size() ? ext[i] : ' ';
    ++slot;
  }
  std::string file(16 + image.size(), '\0');
  file[0] = static_cast<char>(0x96);
  file[1] = static_cast<char>(0x02);
  file[4] = static_cast<char>(secsize & 0xFF);
  file[5] = static_cast<char>((secsize >> 8) & 0xFF);
  file.replace(16, image.size(), image);
  return file;
}

std::size_t d64_at(int track, int sector)
{
  std::size_t off = 0;
  for (int t = 1; t < track; ++t) {
    int count = 17;
    if (t <= 17)
      count = 21;
    else if (t <= 24)
      count = 19;
    else if (t <= 30)
      count = 18;
    off += static_cast<std::size_t>(count) * 256;
  }
  return off + static_cast<std::size_t>(sector) * 256;
}

std::string d64_disk(const std::vector<std::string>& rows)
{
  std::string file(174848, '\0');
  const std::size_t dir = d64_at(18, 1);
  std::size_t slot = 0;
  for (const auto& row : rows) {
    const auto mark = row.find(' ');
    const unsigned char type = static_cast<unsigned char>(std::stoi(row.substr(0, mark)));
    const std::string name = row.substr(mark + 1);
    const std::size_t ent = dir + slot * 32;
    file[ent + 2] = static_cast<char>(type);
    for (std::size_t i = 0; i < name.size() && i < 16; ++i)
      file[ent + 5 + i] = name[i];
    for (std::size_t i = name.size(); i < 16; ++i)
      file[ent + 5 + i] = static_cast<char>(0xA0);
    ++slot;
  }
  return file;
}

std::string dsk_disk(const std::vector<std::string>& rows)
{
  std::string file(143360, '\0');
  const std::size_t vtoc = (17 * 16) * 256;
  file[vtoc + 1] = 17;
  file[vtoc + 2] = 15;
  const std::size_t dir = (17 * 16 + 15) * 256;
  std::size_t slot = 0;
  for (const auto& row : rows) {
    const auto mark = row.find(' ');
    const unsigned char track = static_cast<unsigned char>(std::stoi(row.substr(0, mark)));
    const std::string name = row.substr(mark + 1);
    const std::size_t ent = dir + 0x0B + slot * 35;
    file[ent] = static_cast<char>(track);
    for (std::size_t i = 0; i < 30; ++i) {
      unsigned char c = i < name.size() ? static_cast<unsigned char>(name[i]) : 0x20;
      file[ent + 3 + i] = static_cast<char>(c | 0x80);
    }
    ++slot;
  }
  return file;
}

void expect_names(const codeit::Catalog& catalog, const std::vector<std::string>& names,
                  const char* what)
{
  if (catalog.entries.size() != names.size()) {
    std::cerr << what << " count " << catalog.entries.size() << "\n";
    for (const auto& entry : catalog.entries)
      std::cerr << "  [" << entry.name << "]\n";
  }
  CHECK(catalog.entries.size() == names.size());
  for (std::size_t i = 0; i < names.size() && i < catalog.entries.size(); ++i) {
    if (catalog.entries[i].name != names[i])
      std::cerr << what << " [" << catalog.entries[i].name << "] want [" << names[i] << "]\n";
    CHECK(catalog.entries[i].name == names[i]);
  }
}

}  // namespace

int main()
{
  const std::vector<Item> demo = {
      {"CODE", 0, "Start", "run"},
      {"CODE", 1, "More", "next"},
      {"MENU", -1, "", "menu"},
      {"STR ", 128, "Hello", "Hi"},
  };
  const auto fork = resource_fork(demo);
  const auto file = macbinary("Demo", "", fork, 129);
  const auto catalog = codeit::read_catalog("demo.bin", file);
  CHECK(catalog.kind == codeit::CatalogKind::MacBinary);
  expect_names(catalog, {"CODE 0 Start", "CODE 1 More", "MENU -1", "STR 128 Hello"}, "demo");
  CHECK(codeit::catalog_status(catalog) == "4 resources.");
  for (const auto& entry : catalog.entries)
    CHECK(entry.name.find("run") == std::string::npos);

  const auto one = macbinary("Demo", "", resource_fork({{"CODE", 7, "Only", "x"}}), 129);
  const auto single = codeit::read_catalog("one.bin", one);
  expect_names(single, {"CODE 7 Only"}, "one");
  CHECK(codeit::catalog_status(single) == "1 resource.");

  const std::string accent(1, static_cast<char>(0x80));
  const auto roman = macbinary("Demo", "", resource_fork({{"CODE", 2, accent, "x"}}), 129);
  const auto roman_list = codeit::read_catalog("roman.bin", roman);
  expect_names(roman_list, {"CODE 2 \xC3\x84"}, "macroman");

  const auto shifted =
      macbinary("Demo", "HELLO", resource_fork({{"ICON", 128, "Picture", "px"}}), 129);
  const auto shifted_list = codeit::read_catalog("shift.bin", shifted);
  expect_names(shifted_list, {"ICON 128 Picture"}, "data fork");

  const auto empty = macbinary("Demo", "", "", 129);
  const auto empty_list = codeit::read_catalog("empty.bin", empty);
  CHECK(empty_list.kind == codeit::CatalogKind::MacBinary);
  CHECK(empty_list.entries.empty());
  CHECK(codeit::catalog_status(empty_list) == "No resources.");

  const auto old = macbinary("Demo", "", resource_fork({{"CODE", -16000, "Owned", "z"}}), 0);
  const auto old_list = codeit::read_catalog("old.bin", old);
  expect_names(old_list, {"CODE -16000 Owned"}, "macbinary i");

  auto bad = file;
  bad[124] = static_cast<char>(static_cast<unsigned char>(bad[124]) ^ 0xFF);
  CHECK(codeit::read_catalog("bad.bin", bad).kind == codeit::CatalogKind::None);
  CHECK(codeit::read_catalog("note.txt", "Hello\n").kind == codeit::CatalogKind::None);
  CHECK(codeit::read_catalog("zero.bin", std::string("\0nope", 5)).kind ==
        codeit::CatalogKind::None);

  auto huge = file;
  huge.append(200, '\0');
  CHECK(codeit::read_catalog("huge.bin", huge).kind == codeit::CatalogKind::None);

  CHECK(codeit::read_catalog(std::string(9, 'a'), std::string(codeit::kCatalogMax + 1, 'a')).kind ==
        codeit::CatalogKind::None);

  const auto atr = atr_disk(128, {"66 HELLO.BAS", "98 NOTES.TXT", "128 OLD.BAS"});
  const auto atr_list = codeit::read_catalog("/tmp/DOS.ATR", atr);
  CHECK(atr_list.kind == codeit::CatalogKind::Atr);
  expect_names(atr_list, {"HELLO.BAS", "NOTES.TXT"}, "atr");
  CHECK(codeit::catalog_status(atr_list) == "2 names.");

  const auto wide = atr_disk(256, {"66 ONE.COM"});
  const auto wide_list = codeit::read_catalog("wide.atr", wide);
  expect_names(wide_list, {"ONE.COM"}, "atr 256");
  CHECK(codeit::catalog_status(wide_list) == "1 name.");

  const auto blank = atr_disk(128, {});
  const auto blank_list = codeit::read_catalog("blank.atr", blank);
  CHECK(blank_list.kind == codeit::CatalogKind::Atr);
  CHECK(blank_list.entries.empty());
  CHECK(codeit::catalog_status(blank_list) == "No names.");
  CHECK(codeit::read_catalog("notes.atr", "Hello\n").kind == codeit::CatalogKind::None);

  std::string notes = "notes";
  notes[0] = static_cast<char>(0xCE);
  notes[1] = static_cast<char>(0xCF);
  notes[2] = static_cast<char>(0xD4);
  notes[3] = static_cast<char>(0xC5);
  notes[4] = static_cast<char>(0xD3);
  const auto d64 = d64_disk({"130 HELLO", std::string("129 ") + notes, "0 GONE"});
  const auto d64_list = codeit::read_catalog("disk.D64", d64);
  CHECK(d64_list.kind == codeit::CatalogKind::D64);
  expect_names(d64_list, {"HELLO", "notes"}, "d64");
  CHECK(codeit::read_catalog("short.d64", std::string(256, '\0')).kind ==
        codeit::CatalogKind::None);

  const auto dsk = dsk_disk({"1 HELLO", "1 STARTUP", "255 GONE"});
  const auto dsk_list = codeit::read_catalog("catalog.dsk", dsk);
  CHECK(dsk_list.kind == codeit::CatalogKind::Dsk);
  expect_names(dsk_list, {"HELLO", "STARTUP"}, "dsk");
  CHECK(codeit::read_catalog("short.dsk", std::string(256, '\0')).kind ==
        codeit::CatalogKind::None);

  return suite_test::done("m120-catalog");
}
