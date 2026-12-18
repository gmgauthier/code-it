/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* gdb is looked up on PATH. It is not part of the package.
 * -batch exits after the command. -ex quit leaves immediately.
 * The argv has no remote target and no port. gdb does not listen. */

struct DebugCommand {
  std::vector<std::string> argv;
  std::string directory;
};

bool plan_debug(const std::string& source, DebugCommand& command);

}  // namespace codeit
