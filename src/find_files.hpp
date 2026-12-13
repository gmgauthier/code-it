/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace codeit {

struct FileHit {
  std::string path;
  int line = 0;
  std::string text;
};

struct FindStats {
  std::vector<FileHit> hits;
  bool capped = false;
};

/* Walks a folder, or one file. Skips symlinks, NUL bytes, files over 1 MiB,
 * and directories named .git, build, or .cache. Lines split on CR, LF, and CRLF.
 * A query that contains a line break does not match across lines. */
FindStats find_in_files(const std::string& root, const std::string& query, bool match_case,
                        std::size_t limit = 500);

}  // namespace codeit
