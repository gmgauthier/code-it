/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* A logical line is three physical lines of 40 columns. */
constexpr int kAtariLineMax = 120;

struct BasicNote {
  int line = 0;
  std::string message;
};

/* ASCII listing. Notes use editor lines, starting at 1. */
std::vector<BasicNote> check_atari_basic(const std::string& text);
std::vector<unsigned char> highlight_atari_basic(const std::string& text);

}  // namespace codeit
