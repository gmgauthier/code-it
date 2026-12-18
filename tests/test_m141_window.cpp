/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "main_window.hpp"
#include "minimap.hpp"

#include "Scintilla.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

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
  Editor& editor()
  {
    return *window_.current()->editor;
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

std::vector<std::string> lines_of(const std::string& text)
{
  std::vector<std::string> lines;
  std::size_t at = 0;
  while (at <= text.size()) {
    const std::size_t stop = text.find('\n', at);
    if (stop == std::string::npos) {
      lines.push_back(text.substr(at));
      break;
    }
    lines.push_back(text.substr(at, stop - at));
    at = stop + 1;
    if (at == text.size())
      break;
  }
  return lines;
}

const char* kMap =
    "/* The minimap draws one mark for each eight columns. */\n"
    "int a;\n"
    "\n"
    "int longer_name(void)\n"
    "{\n"
    "    return 1;\n"
    "}\n";

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m141-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  const auto source = root / "minimap.c";
  {
    std::ofstream out(source);
    out << kMap;
  }
  const auto listed = std::filesystem::weakly_canonical(source);

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(probe.editor().margin_type(2) == SC_MARGIN_TEXT);
  CHECK(probe.editor().margin_width(2) > 0);
  CHECK(probe.editor().margin_width(2) < probe.editor().margin_width(1) * 4);
  CHECK(probe.editor().margin_text(0).empty());
  expect_text(probe.mode_label(), "Traditional", "launch mode");

  probe.open_path(listed.string());
  flush();
  expect_text(probe.language_label(), "C89", "language");
  expect_text(probe.mode_label(), "Traditional", "mode stays");
  CHECK(probe.editor().margin_type(2) == SC_MARGIN_TEXT);
  CHECK(probe.editor().margin_width(2) > 0);
  CHECK(probe.editor().margin_width(2) < probe.editor().margin_width(1) * 4);

  const auto lines = lines_of(probe.editor().text());
  CHECK(lines.size() >= 4);
  for (int line = 0; line < static_cast<int>(lines.size()); ++line) {
    const std::string want = codeit::minimap_bar(lines[static_cast<std::size_t>(line)]);
    const std::string got = probe.editor().margin_text(line);
    if (got != want)
      std::cerr << "margin " << line << " got [" << got << "] want [" << want << "]\n";
    CHECK(got == want);
  }
  CHECK(probe.editor().margin_text(1).size() < probe.editor().margin_text(3).size());
  CHECK(probe.editor().margin_text(2).empty());

  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "check");
  CHECK(probe.note_rows() == 0);
  CHECK(probe.check_sensitive());
  CHECK(probe.editor().margin_width(2) > 0);
  CHECK(probe.editor().margin_text(1) == codeit::minimap_bar(lines[1]));

  CHECK(probe.editor().goto_line(2));
  probe.editor().insert_text("12345678");
  flush();
  const auto grown = lines_of(probe.editor().text());
  CHECK(probe.editor().margin_text(1) == codeit::minimap_bar(grown[1]));
  CHECK(probe.editor().margin_text(1).size() > 1);
  expect_text(probe.mode_label(), "Traditional", "mode after check");

  probe.editor().load("ab\rcd", codeit::LineEnding::Cr);
  flush();
  CHECK(probe.editor().line_count() >= 2);
  CHECK(probe.editor().margin_text(0) == codeit::minimap_bar("ab"));
  CHECK(probe.editor().margin_text(1) == codeit::minimap_bar("cd"));

  return suite_test::done("m141-window");
}
