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
           window_.mac_item_->get_sensitive() && window_.pc_item_->get_sensitive();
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
  char tmpl[] = "/tmp/code-it-m50-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "mac.s68") << "        MOVE.L ThePort(A5),A0\n"
                                       "        _GetNewWindow\n"
                                       "ThePort DS.L 1\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(!probe.check_sensitive());
  CHECK(!probe.machines_sensitive());

  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "st pin");
  CHECK(probe.machines_sensitive());

  probe.choose_macintosh();
  flush();
  expect_text(probe.mode_label(), "16-bit · Macintosh", "mac pin");

  probe.open_path((root / "mac.s68").string());
  flush();
  expect_text(probe.language_label(), "68000", "s68 language");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "mac check");
  CHECK(probe.note_rows() == 0);

  probe.choose_amiga();
  flush();
  expect_text(probe.mode_label(), "16-bit · Amiga", "amiga pin");
  CHECK(probe.assemble_sensitive());
  probe.activate_check();
  flush();
  expect_text(probe.status(), "1 note.", "amiga trap");
  CHECK(probe.note_rows() == 1);
  CHECK(has_note(probe, 2, "Unknown mnemonic."));
  CHECK(!has_note(probe, 1, "That needs A5."));

  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "back to traditional");
  expect_text(probe.language_label(), "68000", "still 68000");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());

  flush();
  const int result = suite_test::done("m50-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
