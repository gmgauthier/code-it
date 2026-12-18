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

  std::string mode_label() const
  {
    return window_.mode_label_.get_text();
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
  void choose_atari()
  {
    window_.atari_item_->set_active(true);
  }
  void choose_commodore()
  {
    window_.commodore_item_->set_active(true);
  }
  void choose_apple()
  {
    window_.apple_item_->set_active(true);
  }
  bool commodore_sensitive() const
  {
    return window_.commodore_item_->get_sensitive();
  }
  bool st_sensitive() const
  {
    return window_.st_item_->get_sensitive();
  }
  void open_path(const std::string& path)
  {
    window_.open_path(path);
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
  char tmpl[] = "/tmp/code-it-m60-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream listing(root / "hello.pet", std::ios::binary);
    listing << std::string("\xC1\x42\x0D", 3);
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  expect_text(probe.mode_label(), "Traditional", "launch");
  CHECK(!probe.commodore_sensitive());
  CHECK(!probe.st_sensitive());
  CHECK(probe.encoding() == codeit::Encoding::Utf8);

  probe.choose_eight_bit();
  flush();
  expect_text(probe.mode_label(), "8-bit · Atari", "eight atari");
  CHECK(probe.commodore_sensitive());
  CHECK(!probe.st_sensitive());
  CHECK(probe.encoding() == codeit::Encoding::Utf8);

  probe.choose_commodore();
  flush();
  expect_text(probe.mode_label(), "8-bit · Commodore", "commodore");
  probe.new_file();
  flush();
  CHECK(probe.pages() == 2);
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Petscii);
  CHECK(probe.ending() == codeit::LineEnding::Petscii);
  const int petscii_page = 1;

  probe.choose_apple();
  flush();
  expect_text(probe.mode_label(), "8-bit · Apple II", "apple");
  probe.set_page(petscii_page);
  flush();
  CHECK(probe.encoding() == codeit::Encoding::Petscii);
  probe.new_file();
  flush();
  CHECK(probe.encoding() == codeit::Encoding::Apple);
  CHECK(probe.ending() == codeit::LineEnding::Apple);

  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "sixteen");
  CHECK(!probe.commodore_sensitive());
  CHECK(probe.st_sensitive());
  CHECK(probe.encoding() == codeit::Encoding::Apple);

  probe.choose_eight_bit();
  flush();
  expect_text(probe.mode_label(), "8-bit · Apple II", "apple remembered");
  probe.choose_atari();
  flush();
  expect_text(probe.mode_label(), "8-bit · Atari", "back to atari");
  probe.new_file();
  flush();
  CHECK(probe.encoding() == codeit::Encoding::Atascii);
  CHECK(probe.ending() == codeit::LineEnding::Atari);

  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "traditional");
  probe.set_page(petscii_page);
  flush();
  CHECK(probe.encoding() == codeit::Encoding::Petscii);
  CHECK(probe.ending() == codeit::LineEnding::Petscii);
  CHECK(!probe.commodore_sensitive());

  probe.open_path((root / "hello.pet").string());
  flush();
  expect_text(probe.mode_label(), "Traditional", "open leaves the mode");
  CHECK(probe.encoding() == codeit::Encoding::Petscii);
  CHECK(probe.ending() == codeit::LineEnding::Petscii);

  flush();
  const int result = suite_test::done("m60-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
