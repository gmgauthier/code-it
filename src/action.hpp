/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

struct ActionNote {
  int line = 0;
  std::string message;
};

/* Action! listing. Notes use editor lines, starting at 1. */
std::vector<ActionNote> check_action(const std::string& text);
std::vector<unsigned char> highlight_action(const std::string& text);

}  // namespace codeit
