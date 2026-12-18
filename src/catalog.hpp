/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace codeit {

/* A catalog is a file the file list can open. The list shows names.
 * It does not edit the bytes inside the file.
 * MacBinary rows are a resource type, id, and name.
 * An Atari .atr, a Commodore .d64, and an Apple .dsk list file names.
 * The extension match ignores case. */

inline constexpr std::size_t kCatalogMax = 8 * 1024 * 1024;

enum class CatalogKind { None, MacBinary, Atr, D64, Dsk };

struct CatalogEntry {
  std::string name;
};

struct Catalog {
  CatalogKind kind = CatalogKind::None;
  std::vector<CatalogEntry> entries;
};

Catalog read_catalog(const std::string& path, const std::string& bytes);
Catalog read_catalog_file(const std::string& path);
std::string catalog_status(const Catalog& catalog);

}  // namespace codeit
