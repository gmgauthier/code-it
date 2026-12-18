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

void expect_note(codeit::UiProbe& probe, const char* what, int line, const char* message)
{
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "1 note.", what);
  CHECK(probe.note_rows() == 1);
  CHECK(has_note(probe, line, message));
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m100-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "plain.s68") << " movec d0,vbr\n";
    std::ofstream(root / "opt10.s68") << " movec d0,vbr\n opt p=68010\n";
    std::ofstream(root / "machine10.s68") << " movec d0,vbr\n machine 68010\n";
    std::ofstream(root / "opt20.s68") << " bra.l next\n opt p=68020\nnext nop\n";
    std::ofstream(root / "machine20.s68") << " bra.l next\n machine 68020\nnext nop\n";
    std::ofstream(root / "only10.s68") << " bra.l next\n opt p=68010\n";
    std::ofstream(root / "high.s68") << " bra.l next\n opt p=68020\n opt p=68000\nnext nop\n";
    std::ofstream(root / "comment.s68") << " ; opt p=68010\n movec d0,vbr\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  expect_text(probe.mode_label(), "Traditional", "launch");
  probe.open_path((root / "plain.s68").string());
  flush();
  expect_text(probe.language_label(), "68000", "plain language");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());
  expect_note(probe, "plain movec", 1, "That needs the 68010.");

  probe.open_path((root / "opt10.s68").string());
  flush();
  expect_done(probe, "opt above");

  probe.open_path((root / "machine10.s68").string());
  flush();
  expect_done(probe, "machine 68010");

  probe.open_path((root / "opt20.s68").string());
  flush();
  expect_done(probe, "opt 68020");

  probe.open_path((root / "machine20.s68").string());
  flush();
  expect_done(probe, "machine 68020");

  probe.open_path((root / "only10.s68").string());
  flush();
  expect_note(probe, "68020 above 68010", 1, "That needs the 68020.");

  probe.open_path((root / "high.s68").string());
  flush();
  expect_done(probe, "lower ask stays up");

  probe.open_path((root / "comment.s68").string());
  flush();
  expect_note(probe, "comment does not ask", 2, "That needs the 68010.");

  probe.open_path((root / "opt10.s68").string());
  flush();
  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "st");
  expect_text(probe.language_label(), "68000", "language stays");
  CHECK(probe.assemble_sensitive());
  expect_done(probe, "st pin");
  probe.choose_amiga();
  flush();
  expect_done(probe, "amiga pin");
  probe.choose_macintosh();
  flush();
  expect_done(probe, "mac pin");
  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "traditional");
  expect_text(probe.language_label(), "68000", "traditional language");
  CHECK(!probe.assemble_sensitive());
  expect_done(probe, "traditional still pinned");

  flush();
  const int result = suite_test::done("m100-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
