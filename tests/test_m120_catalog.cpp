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

  return suite_test::done("m120-catalog");
}
