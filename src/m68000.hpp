/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

struct M68kNote {
  int line = 0;
  std::string message;
};

/* Plain is the Atari ST and the Amiga. Macintosh accepts A-line traps. */
enum class M68kPin { Plain, Macintosh };

/* Motorola / Devpac 68000. The same table serves the Atari ST and the Amiga.
   Plain keeps an A-line word illegal. Macintosh accepts it and treats a DS name
   as A5 storage. 68010 and 68020 forms wait until the file asks. Branch distance
   is not measured. */
std::vector<M68kNote> check_m68000(const std::string& text, M68kPin pin = M68kPin::Plain);
std::vector<unsigned char> highlight_m68000(const std::string& text);

}  // namespace codeit
