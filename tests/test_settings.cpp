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
  CHECK(loaded.theme.empty());
  {
    std::ifstream in(round);
    const std::string body((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(body.find("theme=") == std::string::npos);
  }
  ::unlink(round.c_str());

  const std::string themed = temp_path("theme");
  codeit::Settings night;
  night.theme = "Night";
  night.save(themed);
  codeit::Settings got;
  got.load(themed);
  CHECK(got.theme == "Night");
  {
    std::ifstream in(themed);
    const std::string body((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(body.find("theme=Night") != std::string::npos);
  }
  write_file(themed,
             "[code-it]\n"
             "window-width=960\n"
             "window-height=700\n");
  codeit::Settings kept;
  kept.load(themed);
  CHECK(kept.theme == "Night");
  kept.theme.clear();
  kept.save(themed);
  {
    std::ifstream side(themed + ".theme");
    CHECK(!side.good());
  }
  codeit::Settings cleared;
  cleared.load(themed);
  CHECK(cleared.theme.empty());
  ::unlink(themed.c_str());
  ::unlink((themed + ".theme").c_str());

  const std::string junk = temp_path("junk-theme");
  write_file(junk,
             "[code-it]\n"
             "theme=nope\n");
  codeit::Settings unknown;
  unknown.theme = "Night";
  unknown.load(junk);
  CHECK(unknown.theme.empty());
  ::unlink(junk.c_str());

  const std::string paper = temp_path("paper-theme");
  write_file(paper,
             "[code-it]\n"
             "theme=Paper\n");
  codeit::Settings plain;
  plain.load(paper);
  CHECK(plain.theme.empty());
  ::unlink(paper.c_str());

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

  const std::string opened = temp_path("open");
  codeit::Settings file;
  file.open_paths = {"/tmp/hello.txt", "/tmp/other.txt"};
  file.open_current = "/tmp/other.txt";
  file.save(opened);
  codeit::Settings got_open;
  got_open.load(opened);
  CHECK(got_open.open_paths.size() == 2);
  CHECK(got_open.open_paths[0] == "/tmp/hello.txt");
  CHECK(got_open.open_paths[1] == "/tmp/other.txt");
  CHECK(got_open.open_current == "/tmp/other.txt");
  write_file(opened,
             "[code-it]\n"
             "window-width=960\n"
             "window-height=700\n");
  codeit::Settings from_side;
  from_side.load(opened);
  CHECK(from_side.open_paths.size() == 2);
  CHECK(from_side.open_paths[1] == "/tmp/other.txt");
  CHECK(from_side.open_current == "/tmp/other.txt");
  write_file(opened + ".open", "/tmp/hello.txt\n");
  codeit::Settings old_side;
  old_side.load(temp_path("absent-open"));
  write_file(temp_path("absent-open") + ".open", "/tmp/hello.txt\n");
  old_side.load(temp_path("absent-open"));
  CHECK(old_side.open_paths.size() == 1);
  CHECK(old_side.open_paths[0] == "/tmp/hello.txt");
  from_side.open_paths = {"None"};
  from_side.open_current.clear();
  from_side.save(opened);
  codeit::Settings none;
  none.load(opened);
  CHECK(none.open_paths.size() == 1);
  CHECK(none.open_paths[0] == "None");
  ::unlink(opened.c_str());
  ::unlink((opened + ".open").c_str());
  ::unlink((temp_path("absent-open") + ".open").c_str());

  const std::string project = temp_path("project");
  codeit::Settings folder;
  folder.project_path = "/tmp/proj";
  folder.save(project);
  codeit::Settings got_project;
  got_project.load(project);
  CHECK(got_project.project_path == "/tmp/proj");
  write_file(project,
             "[code-it]\n"
             "window-width=960\n"
             "window-height=700\n");
  codeit::Settings from_project_side;
  from_project_side.load(project);
  CHECK(from_project_side.project_path == "/tmp/proj");
  from_project_side.project_path = "None";
  from_project_side.save(project);
  codeit::Settings no_project;
  no_project.load(project);
  CHECK(no_project.project_path == "None");
  ::unlink(project.c_str());
  ::unlink((project + ".project").c_str());

  return suite_test::done("m0-settings");
}
