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
  std::string mode_label() const
  {
    return window_.mode_label_.get_text();
  }
  int pages() const
  {
    return window_.editor_book_.get_n_pages();
  }
  void set_page(int page)
  {
    window_.editor_book_.set_current_page(page);
  }
  bool check_sensitive() const
  {
    return window_.check_item_->get_sensitive();
  }
  bool assemble_sensitive() const
  {
    return window_.assemble_item_->get_sensitive();
  }
  bool machines_sensitive() const
  {
    return window_.st_item_->get_sensitive() && window_.amiga_item_->get_sensitive() &&
           window_.pc_item_->get_sensitive();
  }
  void choose_traditional()
  {
    window_.traditional_item_->set_active(true);
  }
  void choose_sixteen_bit()
  {
    window_.sixteen_bit_item_->set_active(true);
  }
  void choose_amiga()
  {
    window_.amiga_item_->set_active(true);
  }
  void choose_macintosh()
  {
    window_.mac_item_->set_active(true);
  }
  void choose_8086()
  {
    window_.pc_item_->set_active(true);
  }
  void activate_check()
  {
    window_.check_item_->activate();
  }
  void open_path(const std::string& path)
  {
    window_.open_path(path);
  }
  void set_utility(int page)
  {
    window_.utility_.set_current_page(page);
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

bool has_note(const codeit::UiProbe& probe, int line, const char* message)
{
  for (int row = 0; row < probe.note_rows(); ++row) {
    if (probe.note_line(row) == line && probe.note_text(row) == message)
      return true;
  }
  return false;
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m40-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "wide.c") << "struct Rec {\n"
                                      "  char a;\n"
                                      "  char *p;\n"
                                      "};\n"
                                      "char *p;\n"
                                      "int n = p;\n";
    std::ofstream(root / "clean.c") << "int main(void)\n"
                                       "{\n"
                                       "  return 0;\n"
                                       "}\n";
    std::ofstream(root / "hello.s68") << "        nop\n";
    std::ofstream(root / "flags.c") << "char *p;\n"
                                       "void mark(void)\n"
                                       "{\n"
                                       "    p = p | 0x80000000;\n"
                                       "}\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(!probe.check_sensitive());
  CHECK(!probe.machines_sensitive());

  probe.open_path((root / "wide.c").string());
  flush();
  expect_text(probe.language_label(), "C89", "c language");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "2 notes.", "two notes");
  CHECK(probe.note_rows() == 2);
  CHECK(has_note(probe, 1, "That struct's size differs."));
  CHECK(has_note(probe, 6, "A pointer does not fit in an int."));

  probe.open_path((root / "clean.c").string());
  flush();
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "clean c");
  CHECK(probe.note_rows() == 0);

  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "st pin");
  CHECK(probe.machines_sensitive());

  probe.choose_8086();
  flush();
  expect_text(probe.mode_label(), "16-bit · 8086", "8086 pin");

  probe.open_path((root / "hello.s68").string());
  flush();
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());
  const int s68_page = probe.pages() - 1;

  probe.choose_macintosh();
  flush();
  expect_text(probe.mode_label(), "16-bit · Macintosh", "mac pin");
  probe.open_path((root / "flags.c").string());
  flush();
  expect_text(probe.language_label(), "C89", "flags language");
  const int flags_page = probe.pages() - 1;
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "1 note.", "mac high byte");
  CHECK(has_note(probe, 4, "That uses the high byte of a pointer."));

  probe.choose_amiga();
  flush();
  expect_text(probe.mode_label(), "16-bit · Amiga", "amiga pin");
  probe.set_page(s68_page);
  flush();
  CHECK(probe.assemble_sensitive());
  probe.set_page(flags_page);
  flush();
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "amiga high byte");
  CHECK(probe.note_rows() == 0);

  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "back to traditional");
  probe.set_page(1);
  flush();
  expect_text(probe.language_label(), "C89", "back to c");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());

  flush();
  const int result = suite_test::done("m40-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
