/* SPDX-License-Identifier: Unlicense */

#include "settings.hpp"

#include "theme.hpp"

#include <glib.h>
#include <glibmm/keyfile.h>
#include <glibmm/miscutils.h>

#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <exception>
#include <string>
#include <vector>

namespace codeit {
namespace {

const char* kGroup = "code-it";
const int kDefaultWidth = 960;
const int kDefaultHeight = 700;
const std::size_t kRecentMax = 8;

std::string config_dir()
{
  return Glib::build_filename(Glib::get_user_config_dir(), "code-it");
}

std::string config_path()
{
  return Glib::build_filename(config_dir(), "code-it.ini");
}

std::string file_of(const std::string& path)
{
  return path.empty() ? config_path() : path;
}

std::string theme_sidecar(const std::string& path)
{
  return file_of(path) + ".theme";
}

std::string open_sidecar(const std::string& path)
{
  return file_of(path) + ".open";
}

std::string project_sidecar(const std::string& path)
{
  return file_of(path) + ".project";
}

std::string read_text_file(const std::string& file)
{
  gchar* text = nullptr;
  gsize length = 0;
  if (!g_file_get_contents(file.c_str(), &text, &length, nullptr) || text == nullptr)
    return {};
  std::string body(text, text + length);
  g_free(text);
  return body;
}

std::string read_line_file(const std::string& file)
{
  std::string line = read_text_file(file);
  const auto cut = line.find_first_of("\r\n");
  if (cut != std::string::npos)
    line.resize(cut);
  return line;
}

std::vector<std::string> read_text_lines(const std::string& file)
{
  const std::string body = read_text_file(file);
  std::vector<std::string> lines;
  std::string line;
  for (char ch : body) {
    if (ch == '\n' || ch == '\r') {
      if (!line.empty())
        lines.push_back(line);
      line.clear();
      continue;
    }
    line.push_back(ch);
  }
  if (!line.empty())
    lines.push_back(line);
  return lines;
}

void write_line_file(const std::string& path, const std::string& file, const std::string& line)
{
  if (path.empty())
    g_mkdir_with_parents(config_dir().c_str(), 0700);
  const std::string body = line + "\n";
  if (g_file_set_contents(file.c_str(), body.data(), static_cast<gssize>(body.size()), nullptr) &&
      path.empty())
    ::chmod(file.c_str(), 0600);
}

void write_sidecar(const std::string& path, const std::string& theme)
{
  const std::string file = theme_sidecar(path);
  if (theme.empty() || theme == "Paper" || !known_theme_name(theme)) {
    ::unlink(file.c_str());
    return;
  }
  write_line_file(path, file, theme);
}

std::string get_str(Glib::KeyFile& kf, const char* key)
{
  try {
    if (kf.has_key(kGroup, key))
      return kf.get_string(kGroup, key);
  } catch (const Glib::Error&) {
  }
  return {};
}

bool parse_int(const std::string& text, int& out)
{
  if (text.empty())
    return false;
  try {
    std::size_t used = 0;
    const int value = std::stoi(text, &used);
    if (used != text.size())
      return false;
    out = value;
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

bool size_ok(int width, int height)
{
  return width >= 640 && height >= 480 && width <= 8000 && height <= 8000;
}

}  // namespace

void Settings::load(const std::string& path)
{
  have_size = false;
  width = kDefaultWidth;
  height = kDefaultHeight;
  recent.clear();
  last_dir.clear();
  theme.clear();
  open_paths.clear();
  open_current.clear();
  project_path.clear();

  Glib::KeyFile kf;
  bool loaded = false;
  try {
    kf.load_from_file(file_of(path));
    loaded = kf.has_group(kGroup);
  } catch (const Glib::Error&) {
  }
  if (loaded) {
    int wide = 0;
    int high = 0;
    if (parse_int(get_str(kf, "window-width"), wide) &&
        parse_int(get_str(kf, "window-height"), high) && size_ok(wide, high)) {
      have_size = true;
      width = wide;
      height = high;
    }

    try {
      if (kf.has_key(kGroup, "recent")) {
        for (const auto& item : kf.get_string_list(kGroup, "recent")) {
          const std::string entry = item;
          if (entry.empty())
            continue;
          if (std::find(recent.begin(), recent.end(), entry) != recent.end())
            continue;
          recent.push_back(entry);
          if (recent.size() == kRecentMax)
            break;
        }
      }
    } catch (const Glib::Error&) {
    }
    last_dir = get_str(kf, "last-dir");
    const std::string stored = get_str(kf, "theme");
    if (stored != "Paper" && known_theme_name(stored))
      theme = stored;
  }
  if (theme.empty()) {
    const std::string kept = read_line_file(theme_sidecar(path));
    if (kept != "Paper" && known_theme_name(kept))
      theme = kept;
  }
  if (loaded && kf.has_key(kGroup, "open")) {
    try {
      for (const auto& item : kf.get_string_list(kGroup, "open")) {
        const std::string entry = item;
        if (!entry.empty())
          open_paths.push_back(entry);
      }
    } catch (const Glib::Error&) {
    }
    open_current = get_str(kf, "open-current");
  }
  if (open_paths.empty()) {
    const std::vector<std::string> kept = read_text_lines(open_sidecar(path));
    if (kept.size() > 1) {
      open_current = kept.front();
      open_paths.assign(kept.begin() + 1, kept.end());
    } else {
      open_paths = kept;
      if (!kept.empty() && kept.front() != "None")
        open_current = kept.front();
    }
  }
  if (loaded) {
    const std::string folder = get_str(kf, "project");
    if (!folder.empty())
      project_path = folder;
  }
  if (project_path.empty()) {
    const std::string kept = read_line_file(project_sidecar(path));
    if (!kept.empty())
      project_path = kept;
  }
}

void Settings::save(const std::string& path) const
{
  const std::string file = file_of(path);
  if (path.empty())
    g_mkdir_with_parents(config_dir().c_str(), 0700);

  Glib::KeyFile kf;
  if (have_size && size_ok(width, height)) {
    kf.set_integer(kGroup, "window-width", width);
    kf.set_integer(kGroup, "window-height", height);
  } else {
    kf.set_string(kGroup, "window-width", "");
    kf.set_string(kGroup, "window-height", "");
  }
  if (!recent.empty()) {
    std::vector<Glib::ustring> list;
    list.reserve(recent.size());
    for (const auto& entry : recent)
      list.emplace_back(entry);
    kf.set_string_list(kGroup, "recent", list);
  }
  if (!last_dir.empty())
    kf.set_string(kGroup, "last-dir", last_dir);
  if (!theme.empty() && theme != "Paper" && known_theme_name(theme))
    kf.set_string(kGroup, "theme", theme);
  write_sidecar(path, theme);
  std::vector<std::string> opened;
  for (const auto& entry : open_paths) {
    if (!entry.empty() && entry != "None")
      opened.push_back(entry);
  }
  std::string side;
  if (opened.empty()) {
    kf.set_string(kGroup, "open", "None");
    side = "None\n";
  } else {
    std::vector<Glib::ustring> list;
    list.reserve(opened.size());
    for (const auto& entry : opened)
      list.emplace_back(entry);
    kf.set_string_list(kGroup, "open", list);
    const std::string selected =
        !open_current.empty() && open_current != "None" ? open_current : opened.back();
    kf.set_string(kGroup, "open-current", selected);
    side = selected + "\n";
    for (const auto& entry : opened)
      side += entry + "\n";
  }
  write_line_file(path, open_sidecar(path), side);
  const std::string folder =
      project_path.empty() || project_path == "None" ? std::string("None") : project_path;
  kf.set_string(kGroup, "project", folder);
  write_line_file(path, project_sidecar(path), folder);

  try {
    kf.save_to_file(file);
    if (path.empty())
      ::chmod(file.c_str(), 0600);
  } catch (const Glib::Error&) {
  }
}

void Settings::note_file(const std::string& path)
{
  if (path.empty())
    return;
  recent.erase(std::remove(recent.begin(), recent.end(), path), recent.end());
  recent.insert(recent.begin(), path);
  if (recent.size() > kRecentMax)
    recent.resize(kRecentMax);
  const std::string dir = Glib::path_get_dirname(path);
  if (!dir.empty() && dir != ".")
    last_dir = dir;
}

void Settings::forget_file(const std::string& path)
{
  recent.erase(std::remove(recent.begin(), recent.end(), path), recent.end());
}

}  // namespace codeit
