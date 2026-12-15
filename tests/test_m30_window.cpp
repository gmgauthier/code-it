/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "main_window.hpp"

#include <filesystem>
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

  std::string mode_label() const
  {
    return window_.mode_label_.get_text();
  }
  std::string language_label() const
  {
    return window_.language_label_.get_text();
  }
  Encoding encoding() const
  {
    return window_.current()->encoding;
  }
  LineEnding ending() const
  {
    return window_.current()->ending;
  }
  Language language() const
  {
    return window_.current()->language;
  }
  int pages() const
  {
    return window_.editor_book_.get_n_pages();
  }
  void set_page(int page)
  {
    window_.editor_book_.set_current_page(page);
  }
  void new_file()
  {
    window_.on_new();
  }
  void choose_traditional()
  {
    window_.traditional_item_->set_active(true);
  }
  void choose_eight_bit()
  {
    window_.eight_bit_item_->set_active(true);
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
  bool machines_sensitive() const
  {
    return window_.st_item_->get_sensitive() && window_.amiga_item_->get_sensitive();
  }
  bool check_sensitive() const
  {
    return window_.check_item_->get_sensitive();
  }
  void choose_m68000()
  {
    window_.m68000_item_->activate();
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
  char tmpl[] = "/tmp/code-it-m30-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(probe.pages() == 1);
  expect_text(probe.mode_label(), "Traditional", "launch mode");
  expect_text(probe.language_label(), "Plain", "launch language");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.ending() == codeit::LineEnding::Lf);
  CHECK(!probe.machines_sensitive());
  CHECK(!probe.check_sensitive());

  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "sixteen-bit mode");
  expect_text(probe.language_label(), "Plain", "language after mode");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.ending() == codeit::LineEnding::Lf);
  CHECK(probe.machines_sensitive());

  probe.new_file();
  flush();
  CHECK(probe.pages() == 2);
  expect_text(probe.mode_label(), "16-bit · Atari ST", "mode after new");
  expect_text(probe.language_label(), "68000", "new language");
  CHECK(probe.language() == codeit::Language::M68000);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.ending() == codeit::LineEnding::Lf);
  CHECK(!probe.check_sensitive());

  probe.choose_amiga();
  flush();
  expect_text(probe.mode_label(), "16-bit · Amiga", "amiga");
  expect_text(probe.language_label(), "68000", "language after amiga");
  CHECK(probe.language() == codeit::Language::M68000);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.ending() == codeit::LineEnding::Lf);

  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "back to traditional");
  expect_text(probe.language_label(), "68000", "68000 stays");
  CHECK(probe.language() == codeit::Language::M68000);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(!probe.machines_sensitive());

  probe.set_page(0);
  flush();
  expect_text(probe.mode_label(), "Traditional", "mode stays traditional");
  expect_text(probe.language_label(), "Plain", "launch tab");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.ending() == codeit::LineEnding::Lf);

  probe.choose_eight_bit();
  flush();
  expect_text(probe.mode_label(), "8-bit · Atari", "eight-bit mode");
  expect_text(probe.language_label(), "Plain", "plain stays");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.ending() == codeit::LineEnding::Lf);
  CHECK(!probe.machines_sensitive());

  probe.new_file();
  flush();
  CHECK(probe.pages() == 3);
  expect_text(probe.mode_label(), "8-bit · Atari", "mode after eight-bit new");
  expect_text(probe.language_label(), "Plain", "eight-bit new language");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Atascii);
  CHECK(probe.ending() == codeit::LineEnding::Atari);

  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Amiga", "amiga pin remembered");
  expect_text(probe.language_label(), "Plain", "atascii tab language");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Atascii);
  CHECK(probe.ending() == codeit::LineEnding::Atari);
  CHECK(probe.machines_sensitive());

  probe.choose_st();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "back to st");
  CHECK(probe.encoding() == codeit::Encoding::Atascii);
  CHECK(probe.ending() == codeit::LineEnding::Atari);

  probe.choose_traditional();
  flush();
  probe.set_page(0);
  flush();
  probe.choose_m68000();
  flush();
  expect_text(probe.mode_label(), "Traditional", "language menu leaves the mode");
  expect_text(probe.language_label(), "68000", "language menu");
  CHECK(probe.language() == codeit::Language::M68000);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.ending() == codeit::LineEnding::Lf);
  CHECK(!probe.check_sensitive());

  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "st pin restored");

  flush();
  const int result = suite_test::done("m30-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
