/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

struct Clip {
  std::string name;
  std::string path;
};

std::vector<Clip> list_clips(const std::string& dir);
bool read_clip(const std::string& path, std::string& text);

}  // namespace codeit
