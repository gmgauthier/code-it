/* SPDX-License-Identifier: Unlicense */

#include "assemble.hpp"

#include <filesystem>

namespace codeit {

bool plan_assemble(AssembleFormat format, const std::string& source, AssembleCommand& command)
{
  if (source.empty())
    return false;
  const std::filesystem::path path(source);
  const std::string stem = path.stem().string();
  if (stem.empty())
    return false;
  const std::filesystem::path parent = path.parent_path();
  const char* extension = format == AssembleFormat::Tos ? ".tos" : ".o";
  const std::filesystem::path output =
      parent.empty() ? std::filesystem::path(stem + extension) : parent / (stem + extension);
  command.directory = parent.empty() ? std::string(".") : parent.string();
  command.output = output.string();
  const char* flag = format == AssembleFormat::Tos ? "-Ftos" : "-Fhunk";
  command.argv = {"vasmm68k_mot", flag, "-o", command.output, path.string()};
  return true;
}

}  // namespace codeit
