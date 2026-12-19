/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* ~/.config/code-it/code-it.ini. A missing file is the defaults.
 * A broken size pair falls back to 960 by 700.
 * recent is at most eight paths, newest first.
 * theme is empty for Paper. An unknown name is dropped.
 * open_path is None when every file was closed. */
struct Settings {
  bool have_size = false;
  int width = 960;
  int height = 700;
  std::vector<std::string> recent;
  std::string last_dir;
  std::string theme;
  std::string open_path;

  void load(const std::string& path = {});
  void save(const std::string& path = {}) const;
  void note_file(const std::string& path);
  void forget_file(const std::string& path);
};

}  // namespace codeit
