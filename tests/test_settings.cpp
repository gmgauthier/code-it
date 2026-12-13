/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "settings.hpp"

#include <fstream>
#include <string>
#include <unistd.h>

namespace {

std::string temp_path(const char* name)
{
  return std::string("/tmp/code-it-m0-") + name + "-" + std::to_string(::getpid()) + ".ini";
}

void write_file(const std::string& path, const std::string& text)
{
  std::ofstream out(path);
  out << text;
}

}  // namespace

int main()
{
  codeit::Settings missing;
  missing.load(temp_path("absent"));
  CHECK(!missing.have_size);
  CHECK(missing.width == 960);
  CHECK(missing.height == 700);

  const std::string good = temp_path("good");
  write_file(good,
             "[code-it]\n"
             "window-width=1024\n"
             "window-height=768\n");
  codeit::Settings sized;
  sized.load(good);
  CHECK(sized.have_size);
  CHECK(sized.width == 1024);
  CHECK(sized.height == 768);
  ::unlink(good.c_str());

  const std::string broken = temp_path("broken");
  write_file(broken,
             "[code-it]\n"
             "window-width=banana\n"
             "window-height=768\n");
  codeit::Settings bad;
  bad.load(broken);
  CHECK(!bad.have_size);
  CHECK(bad.width == 960);
  CHECK(bad.height == 700);
  ::unlink(broken.c_str());

  const std::string tiny = temp_path("tiny");
  write_file(tiny,
             "[code-it]\n"
             "window-width=100\n"
             "window-height=100\n");
  codeit::Settings small;
  small.load(tiny);
  CHECK(!small.have_size);
  ::unlink(tiny.c_str());

  const std::string round = temp_path("round");
  codeit::Settings saved;
  saved.have_size = true;
  saved.width = 1100;
  saved.height = 720;
  saved.save(round);
  codeit::Settings loaded;
  loaded.load(round);
  CHECK(loaded.have_size);
  CHECK(loaded.width == 1100);
  CHECK(loaded.height == 720);
  ::unlink(round.c_str());

  return suite_test::done("m0-settings");
}
