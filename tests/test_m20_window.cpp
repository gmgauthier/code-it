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
  std::string text() const
  {
    return window_.current()->editor->text();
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
  char tmpl[] = "/tmp/code-it-m20-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "sample.py") << "def main():\n    return 1\n";
    std::ofstream listing(root / "listing.txt", std::ios::binary);
    listing << "10 PRINT\x9b";
  }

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

  probe.choose_eight_bit();
  flush();
  expect_text(probe.mode_label(), "8-bit · Atari", "eight-bit mode");
  expect_text(probe.language_label(), "Plain", "language after mode");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  CHECK(probe.ending() == codeit::LineEnding::Lf);

  probe.new_file();
  flush();
  CHECK(probe.pages() == 2);
  expect_text(probe.mode_label(), "8-bit · Atari", "mode after new");
  expect_text(probe.language_label(), "Plain", "new language");
  CHECK(probe.language() == codeit::Language::Plain);
  CHECK(probe.encoding() == codeit::Encoding::Atascii);
  CHECK(probe.ending() == codeit::LineEnding::Atari);

  probe.open_path((root / "sample.py").string());
  flush();
  expect_text(probe.language_label(), "Python", "python");
  CHECK(probe.language() == codeit::Language::Python);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);

  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "back to traditional");
  expect_text(probe.language_label(), "Python", "python stays");
  CHECK(probe.language() == codeit::Language::Python);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);

  probe.set_page(1);
  flush();
  expect_text(probe.mode_label(), "Traditional", "mode stays traditional");
  expect_text(probe.language_label(), "Plain", "atascii tab");
  CHECK(probe.encoding() == codeit::Encoding::Atascii);
  CHECK(probe.ending() == codeit::LineEnding::Atari);

  probe.open_path((root / "listing.txt").string());
  flush();
  expect_text(probe.mode_label(), "Traditional", "open leaves the mode");
  expect_text(probe.language_label(), "Plain", "listing language");
  CHECK(probe.encoding() == codeit::Encoding::Atascii);
  CHECK(probe.ending() == codeit::LineEnding::Atari);
  expect_text(probe.text(), "10 PRINT\n", "listing text");

  flush();
  const int result = suite_test::done("m20-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
