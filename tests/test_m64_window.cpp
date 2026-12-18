/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "main_window.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <unistd.h>

namespace codeit {

class UiProbe {
 public:
  explicit UiProbe(MainWindow& window)
      : window_(window)
  {
  }

  std::string status() const
  {
    return window_.ready_.get_text();
  }
  std::string language_label() const
  {
    return window_.language_label_.get_text();
  }
  Language language() const
  {
    return window_.current()->language;
  }
  bool check_sensitive() const
  {
    return window_.check_item_->get_sensitive();
  }
  void activate_check()
  {
    window_.check_item_->activate();
  }
  void open_path(const std::string& path)
  {
    window_.open_path(path);
  }
  int note_rows() const
  {
    return static_cast<int>(window_.notes_->children().size());
  }
  std::string note_text(int row) const
  {
    const Glib::ustring text =
        (*window_.notes_->children()[static_cast<std::size_t>(row)])[window_.hit_columns_.text];
    return text;
  }

 private:
  MainWindow& window_;
};

}  // namespace codeit

namespace {

void flush()
{
  while (gtk_events_pending())
    gtk_main_iteration_do(FALSE);
}

void expect_text(const std::string& got, const std::string& want, const char* what)
{
  if (got != want)
    std::cerr << what << " got [" << got << "] want [" << want << "]\n";
  CHECK(got == want);
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m64-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "hello.cb35")
        << "10 REM BASIC 3.5\n20 DO\n30 PRINT \"HI\"\n40 LOOP\n50 IF A THEN 60:ELSE 70\n"
           "60 PRINT \"Y\"\n70 END\n";
    std::ofstream(root / "bad.cb35") << "10 DO\n20 SPRITE 1,1,1\n";
    std::ofstream(root / "old.cb2") << "10 ELSE\n";
    std::ofstream(root / "HELLO.CB35") << "10 PRINT \"NO\"\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  probe.open_path((root / "hello.cb35").string());
  flush();
  expect_text(probe.language_label(), "BASIC 3.5", "language");
  CHECK(probe.language() == codeit::Language::Cbm35);
  CHECK(probe.check_sensitive());
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "clean");
  CHECK(probe.note_rows() == 0);

  probe.open_path((root / "bad.cb35").string());
  flush();
  probe.activate_check();
  flush();
  expect_text(probe.status(), "2 notes.", "bad");
  CHECK(probe.note_rows() == 2);
  expect_text(probe.note_text(0), "Unknown keyword.", "sprite");
  expect_text(probe.note_text(1), "Broken statement.", "do");

  probe.open_path((root / "old.cb2").string());
  flush();
  expect_text(probe.language_label(), "Commodore BASIC", "cb2");
  CHECK(probe.language() == codeit::Language::Cbm2);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "1 note.", "else");
  expect_text(probe.note_text(0), "Unknown keyword.", "cb2 else");

  probe.open_path((root / "HELLO.CB35").string());
  flush();
  expect_text(probe.language_label(), "Plain", "upper");
  CHECK(probe.language() == codeit::Language::Plain);

  flush();
  const int result = suite_test::done("m64-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
