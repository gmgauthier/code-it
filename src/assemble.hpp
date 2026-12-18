/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* vasmm68k_mot is looked up on PATH. It is not part of the package.
 * Tos writes a TOS executable. Hunk asks for an Amiga hunk object.
 * MacBinary asks vasm for a raw image, then macstream -d. macstream writes
 * a MacBinary stream on stdout. That program is not part of the package.
 * Effectus is the Action! compiler on PATH, Effectus 0.5.6. It is not in
 * the package. -o:xex is the binary extension and -target:a8 is the Atari.
 * The tool writes name.xex beside the source. */

enum class AssembleFormat { Tos, Hunk, MacBinary, Effectus };

struct AssembleCommand {
  std::vector<std::string> argv;
  std::vector<std::string> macbinary;
  std::string directory;
  std::string output;
  std::string image;
};

bool plan_assemble(AssembleFormat format, const std::string& source, AssembleCommand& command);

}  // namespace codeit
