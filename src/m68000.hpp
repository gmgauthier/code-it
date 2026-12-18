/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

struct M68kNote {
  int line = 0;
  std::string message;
};

/* Plain is the Amiga and the 8086: an A-line word is illegal. AtariSt accepts
   the Line-A opcodes $A000 through $A00F and no other A-line word. Macintosh
   accepts $A000 through $AFFF, a _Name trap, and A5 storage. */
enum class M68kPin { Plain, Macintosh, AtariSt };

/* Motorola / Devpac 68000. The same table serves the Atari ST and the Amiga.
   Plain keeps an A-line word illegal. The Atari ST pin accepts $A000 through
   $A00F. Macintosh accepts an A-line trap and treats a DS name as A5 storage.
   68010 and 68020 forms wait until the file asks. Branch distance is not
   measured. */
std::vector<M68kNote> check_m68000(const std::string& text, M68kPin pin = M68kPin::Plain);
std::vector<unsigned char> highlight_m68000(const std::string& text);

}  // namespace codeit
