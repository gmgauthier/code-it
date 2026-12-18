/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "main_window.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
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
  Encoding encoding() const
  {
    return window_.current()->encoding;
  }
  std::string text() const
  {
    return window_.current()->editor->text();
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
  bool save()
  {
    return window_.write_buffer(*window_.current(), window_.current()->path);
  }
  void close_current()
  {
    window_.close_at(window_.editor_book_.get_current_page());
  }
  int note_rows() const
  {
    return static_cast<int>(window_.notes_->children().size());
  }

 private:
  MainWindow& window_;
};

}  // namespace codeit

namespace {

const char kHello[] =
    "\x0D\x08\x0A\x00\xB2\x20"
    "APPLE\x00"
    "\x18\x08\x14\x00\xBA\x20\"HI\"\x00"
    "\x1F\x08\x1E\x00\xA0\x31\x00"
    "\x00\x00";

const char kListing[] = "10 REM APPLE\n20 PRINT \"HI\"\n30 COLOR=1\n";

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

std::string read_file(const std::filesystem::path& path)
{
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), {});
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m71-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "hello.apt", std::ios::binary).write(kHello, sizeof(kHello) - 1);
    std::ofstream(root / "HELLO.APT") << "10 PRINT \"NO\"\n";
    std::ofstream(root / "hello.aps") << "10 PRINT \"HI\"\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  probe.open_path((root / "hello.apt").string());
  flush();
  expect_text(probe.language_label(), "Applesoft", "language");
  CHECK(probe.language() == codeit::Language::Applesoft);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  expect_text(probe.text(), kListing, "listing");
  CHECK(probe.check_sensitive());
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "clean");
  CHECK(probe.note_rows() == 0);

  CHECK(probe.save());
  flush();
  expect_text(read_file(root / "hello.apt"), kListing, "saved");
  probe.close_current();
  flush();
  probe.open_path((root / "hello.apt").string());
  flush();
  expect_text(probe.text(), kListing, "reopen");
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "reopen check");

  probe.open_path((root / "HELLO.APT").string());
  flush();
  expect_text(probe.language_label(), "Plain", "upper");
  CHECK(probe.language() == codeit::Language::Plain);

  probe.open_path((root / "hello.aps").string());
  flush();
  expect_text(probe.language_label(), "Applesoft", "aps");
  expect_text(probe.text(), "10 PRINT \"HI\"\n", "aps text");

  flush();
  const int result = suite_test::done("m71-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
