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
  bool assemble_sensitive() const
  {
    return window_.assemble_item_->get_sensitive();
  }
  void choose_traditional()
  {
    window_.traditional_item_->set_active(true);
  }
  void choose_sixteen_bit()
  {
    window_.sixteen_bit_item_->set_active(true);
  }
  void choose_st()
  {
    window_.st_item_->set_active(true);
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

void expect_done(codeit::UiProbe& probe, const char* what)
{
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", what);
  CHECK(probe.note_rows() == 0);
}

void expect_count(codeit::UiProbe& probe, const char* what, const char* status, int rows)
{
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), status, what);
  CHECK(probe.note_rows() == rows);
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m110-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "linea.s68") << " $A000\n $A00F\n rts\n";
    std::ofstream(root / "past.s68") << " $A010\n _Init\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  expect_text(probe.mode_label(), "Traditional", "launch");
  probe.open_path((root / "linea.s68").string());
  flush();
  expect_text(probe.language_label(), "68000", "linea language");
  const int linea_page = probe.pages() - 1;
  expect_done(probe, "traditional st");

  probe.open_path((root / "past.s68").string());
  flush();
  const int past_page = probe.pages() - 1;
  expect_count(probe, "past on st", "2 notes.", 2);
  CHECK(has_note(probe, 1, "Unknown mnemonic."));
  CHECK(has_note(probe, 2, "Unknown mnemonic."));

  probe.set_page(linea_page);
  flush();
  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "st");
  expect_text(probe.language_label(), "68000", "language stays");
  CHECK(probe.assemble_sensitive());
  expect_done(probe, "st pin");

  probe.choose_amiga();
  flush();
  expect_count(probe, "amiga", "2 notes.", 2);
  CHECK(has_note(probe, 1, "Unknown mnemonic."));
  CHECK(has_note(probe, 2, "Unknown mnemonic."));

  probe.choose_macintosh();
  flush();
  expect_done(probe, "mac linea");
  probe.set_page(past_page);
  flush();
  expect_done(probe, "mac past");

  probe.set_page(linea_page);
  flush();
  probe.choose_8086();
  flush();
  expect_text(probe.mode_label(), "16-bit · 8086", "8086");
  CHECK(!probe.assemble_sensitive());
  expect_count(probe, "8086", "2 notes.", 2);

  probe.choose_st();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "st again");
  expect_done(probe, "st again");
  probe.set_page(past_page);
  flush();
  expect_count(probe, "past again", "2 notes.", 2);

  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "traditional");
  probe.set_page(linea_page);
  flush();
  expect_text(probe.language_label(), "68000", "traditional language");
  expect_done(probe, "traditional again");

  flush();
  const int result = suite_test::done("m110-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
