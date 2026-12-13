/* SPDX-License-Identifier: Unlicense */

#include "language.hpp"

namespace codeit {
namespace {

std::string extension_of(const std::string& path)
{
  const auto slash = path.find_last_of('/');
  const std::string base = slash == std::string::npos ? path : path.substr(slash + 1);
  const auto dot = base.find_last_of('.');
  if (dot == std::string::npos || dot == 0)
    return {};
  return base.substr(dot);
}

std::string basename_of(const std::string& path)
{
  const auto slash = path.find_last_of('/');
  if (slash == std::string::npos)
    return path;
  return path.substr(slash + 1);
}

}  // namespace

const char* language_name(Language language)
{
  if (language == Language::C89)
    return "C89";
  if (language == Language::Cpp)
    return "C++";
  if (language == Language::Make)
    return "Make";
  if (language == Language::Markdown)
    return "Markdown";
  return "Plain";
}

Language language_from_path(const std::string& path)
{
  if (path.empty())
    return Language::Plain;
  const std::string base = basename_of(path);
  if (base == "Makefile" || base == "makefile" || base == "GNUmakefile")
    return Language::Make;
  const std::string ext = extension_of(path);
  if (ext == ".c" || ext == ".h")
    return Language::C89;
  if (ext == ".cpp" || ext == ".cc" || ext == ".cxx" || ext == ".hh" || ext == ".hpp" ||
      ext == ".hxx" || ext == ".C")
    return Language::Cpp;
  if (ext == ".mk")
    return Language::Make;
  if (ext == ".md" || ext == ".markdown")
    return Language::Markdown;
  return Language::Plain;
}

}  // namespace codeit
