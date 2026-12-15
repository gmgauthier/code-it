/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

struct M68kNote {
  int line = 0;
  std::string message;
};

/* Motorola / Devpac 68000. The same table serves the Atari ST and the Amiga.
   68010 and 68020 forms wait until the file asks. Branch distance is not measured. */
std::vector<M68kNote> check_m68000(const std::string& text);
std::vector<unsigned char> highlight_m68000(const std::string& text);

}  // namespace codeit
