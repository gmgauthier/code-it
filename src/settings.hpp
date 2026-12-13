/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>

namespace codeit {

/* ~/.config/code-it/code-it.ini. A missing file is the defaults.
 * A broken size pair falls back to 960 by 700. */
struct Settings {
  bool have_size = false;
  int width = 960;
  int height = 700;

  void load(const std::string& path = {});
  void save(const std::string& path = {}) const;
};

}  // namespace codeit
