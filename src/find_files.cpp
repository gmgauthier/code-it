/* SPDX-License-Identifier: Unlicense */

#include "find_files.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

namespace codeit {
namespace {

const std::size_t kMaxBytes = 1024 * 1024;

char fold_ascii(unsigned char ch)
{
  if (ch >= 'A' && ch <= 'Z')
    return static_cast<char>(ch - 'A' + 'a');
  return static_cast<char>(ch);
}

bool contains(std::string_view line, std::string_view query, bool match_case)
{
  if (query.empty() || query.size() > line.size())
    return false;
  if (match_case)
    return line.find(query) != std::string_view::npos;
  const auto same = [](char left, char right) {
    return fold_ascii(static_cast<unsigned char>(left)) ==
           fold_ascii(static_cast<unsigned char>(right));
  };
  return std::search(line.begin(), line.end(), query.begin(), query.end(), same) != line.end();
}

bool push_hit(FindStats& stats, FileHit hit, std::size_t limit)
{
  if (stats.hits.size() >= limit) {
    stats.capped = true;
    return false;
  }
  stats.hits.push_back(std::move(hit));
  return true;
}

bool scan_bytes(const std::filesystem::path& path, std::string_view bytes, std::string_view query,
                bool match_case, std::size_t limit, FindStats& stats)
{
  std::size_t start = 0;
  int line = 1;
  for (std::size_t i = 0; i < bytes.size();) {
    if (bytes[i] != '\n' && bytes[i] != '\r') {
      ++i;
      continue;
    }
    if (contains(bytes.substr(start, i - start), query, match_case) &&
        !push_hit(stats, FileHit{path.string(), line, std::string(bytes.substr(start, i - start))},
                  limit))
      return false;
    if (bytes[i] == '\r' && i + 1 < bytes.size() && bytes[i + 1] == '\n')
      i += 2;
    else
      ++i;
    start = i;
    ++line;
  }
  if (start < bytes.size()) {
    if (contains(bytes.substr(start), query, match_case) &&
        !push_hit(stats, FileHit{path.string(), line, std::string(bytes.substr(start))}, limit))
      return false;
  }
  return true;
}

bool scan_file(const std::filesystem::path& path, std::string_view query, bool match_case,
               std::size_t limit, FindStats& stats)
{
  std::error_code ec;
  if (std::filesystem::is_symlink(path, ec))
    return true;
  const auto size = std::filesystem::file_size(path, ec);
  if (ec || size > kMaxBytes)
    return true;
  std::ifstream in(path, std::ios::binary);
  if (!in)
    return true;
  std::string bytes(static_cast<std::size_t>(size), '\0');
  if (size > 0)
    in.read(bytes.data(), static_cast<std::streamsize>(size));
  if (!in)
    return true;
  if (bytes.find('\0') != std::string::npos)
    return true;
  return scan_bytes(path, bytes, query, match_case, limit, stats);
}

bool skipped_dir(const std::filesystem::path& path)
{
  const std::string name = path.filename().string();
  return name == ".git" || name == "build" || name == ".cache";
}

bool scan_dir(const std::filesystem::path& dir, std::string_view query, bool match_case,
              std::size_t limit, FindStats& stats)
{
  std::error_code ec;
  std::filesystem::directory_iterator it(
      dir, std::filesystem::directory_options::skip_permission_denied, ec);
  if (ec)
    return true;
  const std::filesystem::directory_iterator end;
  while (it != end) {
    const std::filesystem::directory_entry entry = *it;
    it.increment(ec);
    if (ec)
      return true;
    std::error_code kind;
    if (entry.is_symlink(kind))
      continue;
    if (entry.is_directory(kind)) {
      if (skipped_dir(entry.path()))
        continue;
      if (!scan_dir(entry.path(), query, match_case, limit, stats))
        return false;
      continue;
    }
    if (entry.is_regular_file(kind)) {
      if (!scan_file(entry.path(), query, match_case, limit, stats))
        return false;
    }
  }
  return true;
}

}  // namespace

FindStats find_in_files(const std::string& root, const std::string& query, bool match_case,
                        std::size_t limit)
{
  FindStats stats;
  if (query.empty() || root.empty() || limit == 0)
    return stats;
  const std::filesystem::path path(root);
  std::error_code ec;
  if (std::filesystem::is_symlink(path, ec))
    return stats;
  if (std::filesystem::is_regular_file(path, ec))
    scan_file(path, query, match_case, limit, stats);
  else if (std::filesystem::is_directory(path, ec))
    scan_dir(path, query, match_case, limit, stats);
  std::sort(stats.hits.begin(), stats.hits.end(), [](const FileHit& left, const FileHit& right) {
    if (left.path != right.path)
      return left.path < right.path;
    return left.line < right.line;
  });
  return stats;
}

}  // namespace codeit
