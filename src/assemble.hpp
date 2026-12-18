/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* vasmm68k_mot is looked up on PATH. It is not part of the package.
 * Tos writes a TOS executable. Hunk asks for an Amiga hunk object.
 * MacBinary asks vasm for a raw image, then macstream -d. macstream writes
 * a MacBinary stream on stdout. That program is not part of the package. */

enum class AssembleFormat { Tos, Hunk, MacBinary };

struct AssembleCommand {
  std::vector<std::string> argv;
  std::vector<std::string> macbinary;
  std::string directory;
  std::string output;
  std::string image;
};

bool plan_assemble(AssembleFormat format, const std::string& source, AssembleCommand& command);

}  // namespace codeit
