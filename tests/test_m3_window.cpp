/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "highlight.hpp"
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
  Gtk::MenuItem* find_item()
  {
    return window_.find_item_;
  }
  void set_find(const std::string& text)
  {
    window_.find_entry_->set_text(text);
  }
  void find_next()
  {
    window_.find_dialog_->response(MainWindow::kFindNext);
  }
  void open_path(const std::string& path)
  {
    window_.open_path(path);
  }
  int symbol_rows() const
  {
    return static_cast<int>(window_.symbols_->children().size());
  }
  std::string symbol_name(int row) const
  {
    const Glib::ustring name =
        (*window_.symbols_->children()[static_cast<std::size_t>(row)])[window_.symbol_columns_.name];
    return name;
  }
  int symbol_line(int row) const
  {
    return (*window_.symbols_->children()[static_cast<std::size_t>(row)])[window_.symbol_columns_.line];
  }
  void activate_symbol(int row)
  {
    const auto iter = window_.symbols_->children()[static_cast<std::size_t>(row)];
    window_.symbol_list_.row_activated(window_.symbols_->get_path(iter),
                                       *window_.symbol_list_.get_column(0));
  }
  int clip_rows() const
  {
    return static_cast<int>(window_.clips_->children().size());
  }
  std::string clip_name(int row) const
  {
    const Glib::ustring name =
        (*window_.clips_->children()[static_cast<std::size_t>(row)])[window_.clip_columns_.name];
    return name;
  }
  void activate_clip(int row)
  {
    const auto iter = window_.clips_->children()[static_cast<std::size_t>(row)];
    window_.clip_list_.row_activated(window_.clips_->get_path(iter), *window_.clip_list_.get_column(0));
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
  char tmpl[] = "/tmp/code-it-m3-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  const auto clips = root / "code-it" / "clips";
  std::filesystem::create_directories(clips);
  {
    std::ofstream(clips / "greet.txt") << "HOWDY";
    std::ofstream(root / "sample.c") << "int main(void)\n{\n  return 0;\n}\n";
    std::ofstream(root / "sample.py") << "def main():\n    return 1\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  probe.open_path((root / "sample.c").string());
  flush();
  expect_text(probe.language_label(), "C89", "language");
  const int style = probe.editor().style_at(0);
  if (style != codeit::kStyleKeyword)
    std::cerr << "style_at(0) " << style << "\n";
  CHECK(style == codeit::kStyleKeyword);

  int main_row = -1;
  for (int row = 0; row < probe.symbol_rows(); ++row) {
    if (probe.symbol_name(row) == "main" && probe.symbol_line(row) == 1)
      main_row = row;
  }
  if (main_row < 0)
    std::cerr << "symbols " << probe.symbol_rows() << "\n";
  CHECK(main_row >= 0);
  CHECK(probe.editor().goto_line(3));
  CHECK(probe.editor().current_line() == 3);
  if (main_row >= 0)
    probe.activate_symbol(main_row);
  CHECK(probe.editor().current_line() == 1);

  CHECK(probe.editor().edge_column() == 80);
  probe.find_item()->activate();
  flush();
  probe.set_find("return");
  probe.find_next();
  expect_text(probe.editor().selection_text(), "return", "find");
  expect_text(probe.status(), "Found.", "found");

  int greet = -1;
  for (int row = 0; row < probe.clip_rows(); ++row) {
    if (probe.clip_name(row) == "greet.txt")
      greet = row;
  }
  CHECK(greet >= 0);
  probe.editor().goto_line(1);
  if (greet >= 0)
    probe.activate_clip(greet);
  flush();
  CHECK(probe.editor().text().find("HOWDY") != std::string::npos);

  probe.open_path((root / "sample.py").string());
  flush();
  expect_text(probe.language_label(), "Python", "python");
  const int py_style = probe.editor().style_at(0);
  if (py_style != codeit::kStyleKeyword)
    std::cerr << "python style " << py_style << "\n";
  CHECK(py_style == codeit::kStyleKeyword);

  flush();
  const int result = suite_test::done("m3-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
