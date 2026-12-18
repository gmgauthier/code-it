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
  int note_line(int row) const
  {
    return (*window_.notes_->children()[static_cast<std::size_t>(row)])[window_.hit_columns_.line];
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
  char tmpl[] = "/tmp/code-it-m62-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "hello.aps")
        << "10 REM Applesoft\n20 FOR I=1 TO 3\n30 PRINT \"HI\"\n40 NEXT I\n50 HOME\n60 COLOR=1\n"
           "70 HIMEM: 8192\n";
    std::ofstream(root / "bad.aps") << "10 ZIP\n20 GOTO\n30 FOR I=1 TO 2\n40 GOTO 99\n";
    std::ofstream(root / "HELLO.APS") << "10 PRINT \"NO\"\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(!probe.check_sensitive());
  probe.open_path((root / "hello.aps").string());
  flush();
  expect_text(probe.language_label(), "Applesoft", "language");
  CHECK(probe.language() == codeit::Language::Applesoft);
  CHECK(probe.check_sensitive());
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "clean");
  CHECK(probe.note_rows() == 0);

  probe.open_path((root / "bad.aps").string());
  flush();
  probe.activate_check();
  flush();
  expect_text(probe.status(), "4 notes.", "bad");
  CHECK(probe.note_rows() == 4);
  CHECK(probe.note_line(0) == 1);
  expect_text(probe.note_text(0), "Unknown keyword.", "zip");
  CHECK(probe.note_line(1) == 2);
  expect_text(probe.note_text(1), "Broken statement.", "goto");
  CHECK(probe.note_line(2) == 3);
  expect_text(probe.note_text(2), "FOR without NEXT.", "for");
  CHECK(probe.note_line(3) == 4);
  expect_text(probe.note_text(3), "No such line.", "missing");

  probe.open_path((root / "HELLO.APS").string());
  flush();
  expect_text(probe.language_label(), "Plain", "upper");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(!probe.check_sensitive());

  flush();
  const int result = suite_test::done("m62-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
