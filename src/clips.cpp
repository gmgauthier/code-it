/* SPDX-License-Identifier: Unlicense */

#include "clips.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace codeit {

std::vector<Clip> list_clips(const std::string& dir)
{
  std::vector<Clip> clips;
  std::error_code ec;
  if (dir.empty() || !std::filesystem::is_directory(dir, ec))
    return clips;
  std::filesystem::directory_iterator it(dir, ec);
  if (ec)
    return clips;
  const std::filesystem::directory_iterator end;
  for (; it != end; it.increment(ec)) {
    if (ec) {
      ec.clear();
      continue;
    }
    const std::string name = it->path().filename().string();
    if (name.empty() || name[0] == '.')
      continue;
    std::error_code file_ec;
    if (!it->is_regular_file(file_ec))
      continue;
    Clip clip;
    clip.name = name;
    clip.path = it->path().string();
    clips.push_back(std::move(clip));
  }
  std::sort(clips.begin(), clips.end(),
            [](const Clip& left, const Clip& right) { return left.name < right.name; });
  return clips;
}

bool read_clip(const std::string& path, std::string& text)
{
  text.clear();
  std::error_code ec;
  if (path.empty() || !std::filesystem::is_regular_file(path, ec))
    return false;
  std::ifstream in(path, std::ios::binary);
  if (!in)
    return false;
  in.seekg(0, std::ios::end);
  const auto size = in.tellg();
  if (size < 0)
    return false;
  in.seekg(0, std::ios::beg);
  std::string bytes(static_cast<std::size_t>(size), '\0');
  if (size > 0)
    in.read(bytes.data(), size);
  if (!in)
    return false;
  text = std::move(bytes);
  return true;
}

}  // namespace codeit
