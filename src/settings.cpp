/* SPDX-License-Identifier: Unlicense */

#include "settings.hpp"

#include <glib.h>
#include <glibmm/keyfile.h>
#include <glibmm/miscutils.h>

#include <sys/stat.h>

#include <exception>
#include <string>

namespace codeit {
namespace {

const char* kGroup = "code-it";
const int kDefaultWidth = 960;
const int kDefaultHeight = 700;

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

  Glib::KeyFile kf;
  try {
    kf.load_from_file(file_of(path));
  } catch (const Glib::Error&) {
    return;
  }
  if (!kf.has_group(kGroup))
    return;

  int wide = 0;
  int high = 0;
  if (parse_int(get_str(kf, "window-width"), wide) &&
      parse_int(get_str(kf, "window-height"), high) && size_ok(wide, high)) {
    have_size = true;
    width = wide;
    height = high;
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

  try {
    kf.save_to_file(file);
    if (path.empty())
      ::chmod(file.c_str(), 0600);
  } catch (const Glib::Error&) {
  }
}

}  // namespace codeit
