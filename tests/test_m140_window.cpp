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
  bool caret_sensitive() const
  {
    return window_.caret_item_->get_sensitive();
  }
  void activate_check()
  {
    window_.check_item_->activate();
  }
  void activate_caret()
  {
    window_.caret_item_->activate();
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

bool has_caret(codeit::Editor& editor, int position)
{
  const int count = editor.selection_count();
  for (int i = 0; i < count; ++i) {
    if (editor.caret_at(i) == position)
      return true;
  }
  return false;
}

const char* kCarets = "/* Two carets can sit in this file. */\n"
                      "#include <stdio.h>\n"
                      "\n"
                      "int left(void)\n"
                      "{\n"
                      "    return 1;\n"
                      "}\n"
                      "\n"
                      "int right(void)\n"
                      "{\n"
                      "    printf(\"Right.\\n\");\n"
                      "    return 2;\n"
                      "}\n";

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m140-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  const auto source = root / "carets.c";
  {
    std::ofstream out(source);
    out << kCarets;
  }
  const std::string body(kCarets);
  const int line2 = static_cast<int>(body.find('\n') + 1);
  const auto listed = std::filesystem::weakly_canonical(source);

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(probe.caret_sensitive());
  CHECK(probe.editor().selection_count() == 1);
  expect_text(probe.mode_label(), "Traditional", "launch mode");

  probe.open_path(listed.string());
  flush();
  expect_text(probe.language_label(), "C89", "language");
  expect_text(probe.mode_label(), "Traditional", "mode stays");
  CHECK(probe.check_sensitive());
  CHECK(probe.caret_sensitive());
  CHECK(probe.editor().selection_count() == 1);
  CHECK(probe.editor().caret_at(0) == 0);

  probe.activate_caret();
  flush();
  CHECK(probe.editor().selection_count() == 2);
  CHECK(has_caret(probe.editor(), 0));
  CHECK(has_caret(probe.editor(), line2));
  CHECK(probe.editor().caret_at(0) != probe.editor().caret_at(1));

  const int length = static_cast<int>(probe.editor().text().size());
  probe.editor().add_caret_at(length);
  CHECK(probe.editor().selection_count() == 3);
  CHECK(has_caret(probe.editor(), length));
  CHECK(has_caret(probe.editor(), 0));
  CHECK(has_caret(probe.editor(), line2));

  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "check");
  CHECK(probe.note_rows() == 0);
  CHECK(probe.editor().selection_count() == 3);
  expect_text(probe.mode_label(), "Traditional", "mode after check");

  return 0;
}
