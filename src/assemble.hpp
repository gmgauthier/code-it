/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* vasmm68k_mot is looked up on PATH. It is not part of the package.
 * Tos writes a TOS executable. Hunk asks for an Amiga hunk object. */

enum class AssembleFormat { Tos, Hunk };

struct AssembleCommand {
  std::vector<std::string> argv;
  std::string directory;
  std::string output;
};

bool plan_assemble(AssembleFormat format, const std::string& source, AssembleCommand& command);

}  // namespace codeit
