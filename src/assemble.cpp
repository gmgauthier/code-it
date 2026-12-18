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
  command.directory = parent.empty() ? std::string(".") : parent.string();
  command.macbinary.clear();
  command.image.clear();
  const auto beside = [&](const std::string& name) {
    return parent.empty() ? std::filesystem::path(name) : parent / name;
  };
  if (format == AssembleFormat::MacBinary) {
    command.image = beside(stem + ".binraw").string();
    command.output = beside(stem + ".bin").string();
    command.argv = {"vasmm68k_mot", "-Fbin", "-o", command.image, path.string()};
    command.macbinary = {"macstream", "-d", command.image};
    return true;
  }
  if (format == AssembleFormat::Effectus) {
    command.output = beside(stem + ".xex").string();
    command.argv = {"effectus", path.string(), "-o:xex", "-target:a8"};
    return true;
  }
  const char* extension = format == AssembleFormat::Tos ? ".tos" : ".o";
  command.output = beside(stem + extension).string();
  const char* flag = format == AssembleFormat::Tos ? "-Ftos" : "-Fhunk";
  command.argv = {"vasmm68k_mot", flag, "-o", command.output, path.string()};
  return true;
}

}  // namespace codeit
