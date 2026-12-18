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
  char tmpl[] = "/tmp/code-it-m63-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "hello.tbx")
        << "10 REM Turbo-BASIC XL\n20 FOR I=1 TO 3\n30 PR. \"HI\"\n40 NEXT I\n"
           "50 WHILE I<3\n60 I=I+1\n70 WEND\n80 . remark\n";
    std::ofstream(root / "bad.tbx") << "10 WHILE 1\n20 WEND\n30 WEND\n40 ELSE\n";
    std::ofstream(root / "greet.aba") << "10 ELSE\n";
    std::ofstream(root / "HELLO.TBX") << "10 PRINT \"NO\"\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  probe.open_path((root / "hello.tbx").string());
  flush();
  expect_text(probe.language_label(), "Turbo-BASIC XL", "language");
  CHECK(probe.language() == codeit::Language::TurboBasic);
  CHECK(probe.check_sensitive());
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "clean");
  CHECK(probe.note_rows() == 0);

  probe.open_path((root / "bad.tbx").string());
  flush();
  probe.activate_check();
  flush();
  expect_text(probe.status(), "1 note.", "bad");
  CHECK(probe.note_rows() == 1);
  CHECK(probe.note_line(0) == 3);
  expect_text(probe.note_text(0), "Broken statement.", "extra wend");

  probe.open_path((root / "greet.aba").string());
  flush();
  expect_text(probe.language_label(), "Atari BASIC", "aba");
  CHECK(probe.language() == codeit::Language::AtariBasic);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "1 note.", "atari else");
  CHECK(probe.note_rows() == 1);
  expect_text(probe.note_text(0), "Unknown keyword.", "else");

  probe.open_path((root / "HELLO.TBX").string());
  flush();
  expect_text(probe.language_label(), "Plain", "upper");
  CHECK(probe.language() == codeit::Language::Plain);

  flush();
  const int result = suite_test::done("m63-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
