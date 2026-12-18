/* SPDX-License-Identifier: Unlicense */

#include "debug.hpp"

#include <filesystem>

namespace codeit {

bool plan_debug(const std::string& source, DebugCommand& command)
{
  if (source.empty())
    return false;
  const std::filesystem::path path(source);
  if (path.filename().empty())
    return false;
  const std::filesystem::path parent = path.parent_path();
  command.directory = parent.empty() ? std::string(".") : parent.string();
  command.argv = {"gdb", "-batch", "-ex", "quit", path.string()};
  return true;
}

}  // namespace codeit
