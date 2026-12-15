/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "highlight.hpp"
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

  Editor& editor()
  {
    return *window_.current()->editor;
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

void expect_styled(codeit::UiProbe& probe, const std::string& token, int want, const char* what)
{
  const std::string text = probe.editor().text();
  const auto at = text.find(token);
  if (at == std::string::npos) {
    std::cerr << what << " missing [" << token << "]\n";
    CHECK(false);
    return;
  }
  bool ok = true;
  for (std::size_t i = 0; i < token.size(); ++i) {
    if (probe.editor().style_at(static_cast<int>(at + i)) != want)
      ok = false;
  }
  if (!ok)
    std::cerr << what << " style " << probe.editor().style_at(static_cast<int>(at)) << " want "
              << want << "\n";
  CHECK(ok);
}

struct Sample {
  const char* file;
  const char* label;
  codeit::Language language;
  bool check;
  const char* token;
  int style;
};

void open_sample(codeit::UiProbe& probe, const std::filesystem::path& path, const Sample& sample)
{
  probe.open_path(path.string());
  flush();
  expect_text(probe.language_label(), sample.label, sample.file);
  CHECK(probe.language() == sample.language);
  CHECK(probe.encoding() == codeit::Encoding::Utf8);
  expect_text(probe.mode_label(), "Traditional", sample.file);
  if (sample.check) {
    CHECK(probe.check_sensitive());
    probe.set_utility(1);
    probe.activate_check();
    flush();
    if (probe.note_rows() != 0)
      std::cerr << sample.file << " note " << probe.note_line(0) << " [" << probe.note_text(0)
                << "]\n";
    expect_text(probe.status(), "Done.", sample.file);
    CHECK(probe.note_rows() == 0);
    CHECK(probe.utility_page() == 0);
  } else {
    CHECK(!probe.check_sensitive());
  }
  expect_styled(probe, sample.token, sample.style, sample.file);
}

}  // namespace

int main(int argc, char** argv)
{
  if (argc < 2)
    return 1;
  const std::filesystem::path examples(argv[1]);

  char tmpl[] = "/tmp/code-it-examples-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  const Sample samples[] = {
      {"traditional/hello.c", "C89", codeit::Language::C89, false, "int", codeit::kStyleKeyword},
      {"traditional/Makefile", "Make", codeit::Language::Make, false, "hello",
       codeit::kStyleHeading},
      {"eight-bit/greet.aba", "Atari BASIC", codeit::Language::AtariBasic, true, "PRINT",
       codeit::kStyleKeyword},
      {"eight-bit/vblank.s65", "6502", codeit::Language::Mos6502, true, "lda",
       codeit::kStyleKeyword},
      {"eight-bit/directives.m65", "6502", codeit::Language::Mos6502, true, "LDA",
       codeit::kStyleKeyword},
      {"eight-bit/dow.act", "Action!", codeit::Language::Action, true, "PROC",
       codeit::kStyleKeyword},
      {"sixteen-bit/hello.s68", "68000", codeit::Language::M68000, true, "move.l",
       codeit::kStyleKeyword},
  };

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(probe.pages() == 1);
  expect_text(probe.mode_label(), "Traditional", "launch mode");
  expect_text(probe.language_label(), "Plain", "launch language");
  CHECK(!probe.check_sensitive());

  int c_page = -1;
  int aba_page = -1;
  for (const auto& sample : samples) {
    open_sample(probe, examples / sample.file, sample);
    const int page = probe.pages() - 1;
    if (std::string(sample.file) == "traditional/hello.c")
      c_page = page;
    if (std::string(sample.file) == "eight-bit/greet.aba")
      aba_page = page;
  }
  CHECK(c_page > 0);
  CHECK(aba_page > c_page);

  probe.set_page(c_page);
  flush();
  expect_text(probe.language_label(), "C89", "back to c");
  CHECK(!probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "mode after c");

  probe.set_page(aba_page);
  flush();
  expect_text(probe.language_label(), "Atari BASIC", "back to aba");
  CHECK(probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "mode after aba");

  flush();
  const int result = suite_test::done("examples-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
