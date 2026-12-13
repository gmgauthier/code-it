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
  CHECK(loaded.recent.empty());
  CHECK(loaded.last_dir.empty());
  ::unlink(round.c_str());

  codeit::Settings seeded;
  seeded.recent.push_back("/tmp/old.txt");
  seeded.last_dir = "/tmp";
  seeded.load(temp_path("absent"));
  CHECK(seeded.recent.empty());
  CHECK(seeded.last_dir.empty());

  codeit::Settings cap;
  for (int i = 0; i < 9; ++i)
    cap.note_file("/tmp/f" + std::to_string(i) + ".txt");
  CHECK(cap.recent.size() == 8);
  CHECK(cap.recent.front() == "/tmp/f8.txt");
  CHECK(cap.recent.back() == "/tmp/f1.txt");
  CHECK(cap.last_dir == "/tmp");
  cap.note_file("/tmp/f1.txt");
  CHECK(cap.recent.size() == 8);
  CHECK(cap.recent.front() == "/tmp/f1.txt");

  const std::string remembered = temp_path("recent");
  cap.save(remembered);
  codeit::Settings again;
  again.load(remembered);
  CHECK(again.recent.size() == 8);
  CHECK(again.recent.front() == "/tmp/f1.txt");
  CHECK(again.last_dir == "/tmp");
  ::unlink(remembered.c_str());

  return suite_test::done("m0-settings");
}
