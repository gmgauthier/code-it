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
  explicit UiProbe(MainWindow& window) : window_(window) {}

  std::string status() const
  {
    return window_.ready_.get_text();
  }
  std::string language_label() const
  {
    return window_.language_label_.get_text();
  }
  std::string mode_label() const
  {
    return window_.mode_label_.get_text();
  }
  Language language() const
  {
    return window_.current()->language;
  }
  Encoding encoding() const
  {
    return window_.current()->encoding;
  }
  int pages() const
  {
    return window_.editor_book_.get_n_pages();
  }
  void set_page(int page)
  {
    window_.editor_book_.set_current_page(page);
  }
  int utility_page() const
  {
    return window_.utility_.get_current_page();
  }
  void set_utility(int page)
  {
    window_.utility_.set_current_page(page);
  }
  bool check_sensitive() const
  {
    return window_.check_item_->get_sensitive();
  }
  bool language_sensitive() const
  {
    return window_.atari_basic_item_->get_sensitive();
  }
  void choose_atari_basic()
  {
    window_.atari_basic_item_->activate();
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
  std::string note_file(int row) const
  {
    const Glib::ustring text =
        (*window_.notes_->children()[static_cast<std::size_t>(row)])[window_.hit_columns_.file];
    return text;
  }
  int current_line() const
  {
    return window_.current()->editor->current_line();
  }
  void activate_note(int row)
  {
    const auto iter = window_.notes_->children()[static_cast<std::size_t>(row)];
    window_.note_list_.row_activated(window_.notes_->get_path(iter),
                                     *window_.note_list_.get_column(0));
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
  char tmpl[] = "/tmp/code-it-m21-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "bad.aba") << "10 PRINT \"HI\"\n20 GOTO 99\n";
    std::ofstream(root / "sample.py") << "def main():\n    return 1\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(probe.pages() == 1);
  expect_text(probe.mode_label(), "Traditional", "launch mode");
  expect_text(probe.language_label(), "Plain", "launch language");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(!probe.check_sensitive());
  CHECK(probe.language_sensitive());

  probe.choose_atari_basic();
  flush();
  expect_text(probe.language_label(), "Atari BASIC", "menu language");
  CHECK(probe.language() == codeit::Language::AtariBasic);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "mode stays");

  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "empty listing");
  CHECK(probe.note_rows() == 0);
  CHECK(probe.utility_page() == 0);

  probe.open_path((root / "bad.aba").string());
  flush();
  CHECK(probe.pages() == 2);
  expect_text(probe.language_label(), "Atari BASIC", "aba language");
  CHECK(probe.language() == codeit::Language::AtariBasic);
  CHECK(probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "open leaves the mode");

  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "1 note.", "one note");
  CHECK(probe.note_rows() == 1);
  CHECK(probe.note_line(0) == 2);
  expect_text(probe.note_text(0), "No such line.", "goto");
  expect_text(probe.note_file(0), "bad.aba", "note file");
  CHECK(probe.utility_page() == 0);
  CHECK(probe.current_line() == 1);

  probe.activate_note(0);
  flush();
  CHECK(probe.current_line() == 2);
  CHECK(probe.language() == codeit::Language::AtariBasic);

  probe.open_path((root / "sample.py").string());
  flush();
  expect_text(probe.language_label(), "Python", "python");
  CHECK(probe.language() == codeit::Language::Python);
  CHECK(!probe.check_sensitive());

  probe.set_page(1);
  flush();
  expect_text(probe.language_label(), "Atari BASIC", "back to aba");
  CHECK(probe.check_sensitive());

  flush();
  const int result = suite_test::done("m21-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
