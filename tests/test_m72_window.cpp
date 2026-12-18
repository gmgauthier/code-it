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

std::string unhex(const char* hex)
{
  std::string out;
  for (std::size_t i = 0; hex[i] != '\0'; i += 2) {
    unsigned value = 0;
    value = hex[i] >= 'a' ? static_cast<unsigned>(hex[i] - 'a' + 10) << 4
                          : static_cast<unsigned>(hex[i] - '0') << 4;
    value |= hex[i + 1] >= 'a' ? static_cast<unsigned>(hex[i + 1] - 'a' + 10)
                               : static_cast<unsigned>(hex[i + 1] - '0');
    out.push_back(static_cast<char>(value));
  }
  return out;
}

const char kPrint[] = "0000000100010101010101010b01000a000a0a200f02484916";
const char kTurbo[] =
    "00000001010102010a010a013001c90000800000000000000a000f0f3e80200e410300000000161400111136802d80"
    "250e"
    "410100000000161e0006063f16";
const char kAtariList[] = "10 PRINT \"HI\"\n";
const char kTurboList[] = "10 WHILE I < 3\n20 I = I + 1\n30 WEND\n";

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
  char tmpl[] = "/tmp/code-it-m72-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    const auto print = unhex(kPrint);
    const auto turbo = unhex(kTurbo);
    std::ofstream(root / "hello.abt", std::ios::binary)
        .write(print.data(), static_cast<std::streamsize>(print.size()));
    std::ofstream(root / "hello.tbt", std::ios::binary)
        .write(turbo.data(), static_cast<std::streamsize>(turbo.size()));
    std::ofstream(root / "HELLO.ABT") << "10 PRINT \"NO\"\n";
    std::ofstream(root / "greet.aba") << "10 PRINT \"HI\"\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  probe.open_path((root / "hello.abt").string());
  flush();
  expect_text(probe.language_label(), "Atari BASIC", "atari");
  CHECK(probe.language() == codeit::Language::AtariBasic);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  expect_text(probe.text(), kAtariList, "atari list");
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "atari check");
  CHECK(probe.note_rows() == 0);
  CHECK(probe.save());
  flush();
  expect_text(read_file(root / "hello.abt"), kAtariList, "atari saved");
  probe.close_current();
  flush();
  probe.open_path((root / "hello.abt").string());
  flush();
  expect_text(probe.text(), kAtariList, "atari reopen");

  probe.open_path((root / "hello.tbt").string());
  flush();
  expect_text(probe.language_label(), "Turbo-BASIC XL", "turbo");
  CHECK(probe.language() == codeit::Language::TurboBasic);
  expect_text(probe.text(), kTurboList, "turbo list");
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "turbo check");
  CHECK(probe.save());
  flush();
  expect_text(read_file(root / "hello.tbt"), kTurboList, "turbo saved");

  probe.open_path((root / "HELLO.ABT").string());
  flush();
  expect_text(probe.language_label(), "Plain", "upper");
  CHECK(probe.language() == codeit::Language::Plain);

  probe.open_path((root / "greet.aba").string());
  flush();
  expect_text(probe.language_label(), "Atari BASIC", "aba");
  expect_text(probe.text(), "10 PRINT \"HI\"\n", "aba text");

  flush();
  const int result = suite_test::done("m72-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
