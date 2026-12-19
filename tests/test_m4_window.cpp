/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "main_window.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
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
  void open_folder(const std::string& path)
  {
    window_.open_folder(path);
  }
  void activate_build()
  {
    window_.build_item_->activate();
  }
  void close_project()
  {
    window_.close_project_item_->activate();
  }
  bool build_sensitive() const
  {
    return window_.build_item_->get_sensitive();
  }
  bool build_tool_sensitive() const
  {
    return window_.build_tool_->get_sensitive();
  }
  bool close_sensitive() const
  {
    return window_.close_project_item_->get_sensitive();
  }
  bool file_rows_visible() const
  {
    return window_.file_scroll_.get_visible();
  }
  std::string title() const
  {
    return window_.get_title();
  }
  bool options_sensitive() const
  {
    return window_.options_item_->get_sensitive();
  }
  int utility_page() const
  {
    return window_.utility_.get_current_page();
  }
  std::vector<std::string> includes() const
  {
    return window_.project_.includes;
  }
  int tool_count() const
  {
    return static_cast<int>(window_.tool_items_.size());
  }
  std::string tool_label(int index) const
  {
    return window_.tool_items_[static_cast<std::size_t>(index)]->get_label();
  }
  std::vector<std::string> tools_menu_labels() const
  {
    std::vector<std::string> labels;
    for (auto* child : window_.tools_menu_->get_children()) {
      auto* item = dynamic_cast<Gtk::MenuItem*>(child);
      if (item == nullptr)
        continue;
      labels.push_back(item->get_label());
    }
    return labels;
  }
  std::vector<std::string> file_names() const
  {
    std::vector<std::string> names;
    collect(window_.files_->children(), names);
    return names;
  }
  bool activate_file(const std::string& name)
  {
    const auto found = find_row(window_.files_->children(), name, false);
    if (!found)
      return false;
    window_.file_list_.row_activated(*found, *window_.file_list_.get_column(0));
    return true;
  }
  bool toggle_directory(const std::string& name)
  {
    const auto found = find_row(window_.files_->children(), name, true);
    if (!found)
      return false;
    window_.file_list_.row_activated(*found, *window_.file_list_.get_column(0));
    return true;
  }
  bool directory_expanded(const std::string& name) const
  {
    const auto found = find_row(window_.files_->children(), name, true);
    if (!found)
      return false;
    return window_.file_list_.row_expanded(*found);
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
  void activate_note(int row)
  {
    const auto iter = window_.notes_->children()[static_cast<std::size_t>(row)];
    window_.note_list_.row_activated(window_.notes_->get_path(iter),
                                     *window_.note_list_.get_column(0));
  }

 private:
  void collect(const Gtk::TreeModel::Children& rows, std::vector<std::string>& names) const
  {
    for (auto iter = rows.begin(); iter != rows.end(); ++iter) {
      const Glib::ustring name = (*iter)[window_.file_columns_.name];
      names.emplace_back(name);
      collect(iter->children(), names);
    }
  }
  std::optional<Gtk::TreeModel::Path> find_row(const Gtk::TreeModel::Children& rows,
                                               const std::string& name, bool directory) const
  {
    for (auto iter = rows.begin(); iter != rows.end(); ++iter) {
      const Glib::ustring got = (*iter)[window_.file_columns_.name];
      const bool is_dir = (*iter)[window_.file_columns_.directory];
      if (std::string(got) == name && is_dir == directory)
        return window_.files_->get_path(iter);
      if (auto nested = find_row(iter->children(), name, directory))
        return nested;
    }
    return std::nullopt;
  }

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

bool contains(const std::vector<std::string>& names, const std::string& want)
{
  for (const auto& name : names) {
    if (name == want)
      return true;
  }
  return false;
}

void expect_name(const std::vector<std::string>& names, const std::string& want, bool present)
{
  if (contains(names, want) != present) {
    std::cerr << want << (present ? " missing\n" : " unexpected\n");
    for (const auto& name : names)
      std::cerr << "  " << name << "\n";
  }
  CHECK(contains(names, want) == present);
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m4-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  std::filesystem::create_directories(root / "proj" / "sub");
  std::filesystem::create_directories(root / "proj" / ".git");
  const auto proj = root / "proj";
  {
    std::ofstream(proj / "code-it.ini") << "[code-it]\n"
                                           "build=/bin/echo main.c:2: from-build\n"
                                           "includes=include;../sys\n"
                                           "extensions=c;h\n"
                                           "\n"
                                           "[lint]\n"
                                           "command=/bin/echo lint\n";
    std::ofstream(proj / "main.c") << "int main(void)\n{\n  return 0;\n}\n";
    std::ofstream(proj / "notes.txt") << "notes\n";
    std::ofstream(proj / "sub" / "other.c") << "int other;\n";
    std::ofstream(proj / ".git" / "hidden.c") << "int hidden;\n";
    std::filesystem::create_symlink("main.c", proj / "alias.c");
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(probe.editor().edge_column() == 80);
  CHECK(!probe.build_sensitive());
  CHECK(!probe.build_tool_sensitive());
  CHECK(!probe.close_sensitive());
  CHECK(!probe.options_sensitive());

  probe.open_folder(proj.string());
  flush();
  const auto names = probe.file_names();
  expect_name(names, "main.c", true);
  expect_name(names, "other.c", true);
  expect_name(names, "sub", true);
  expect_name(names, "notes.txt", false);
  expect_name(names, "hidden.c", false);
  expect_name(names, "alias.c", false);
  CHECK(probe.toggle_directory("sub"));
  flush();
  CHECK(probe.directory_expanded("sub"));
  CHECK(probe.toggle_directory("sub"));
  flush();
  CHECK(!probe.directory_expanded("sub"));

  const auto includes = probe.includes();
  CHECK(includes.size() == 2);
  if (includes.size() == 2) {
    expect_text(includes[0], "include", "include");
    expect_text(includes[1], "../sys", "include 2");
  }
  CHECK(probe.tool_count() == 1);
  if (probe.tool_count() == 1)
    expect_text(probe.tool_label(0), "lint", "lint");
  const auto menu = probe.tools_menu_labels();
  int build_at = -1;
  int lint_at = -1;
  int options_at = -1;
  for (int i = 0; i < static_cast<int>(menu.size()); ++i) {
    if (menu[static_cast<std::size_t>(i)] == "_Build")
      build_at = i;
    if (menu[static_cast<std::size_t>(i)] == "lint")
      lint_at = i;
    if (menu[static_cast<std::size_t>(i)] == "_Options…")
      options_at = i;
  }
  CHECK(build_at >= 0);
  CHECK(lint_at == build_at + 1);
  CHECK(options_at == lint_at + 1);
  CHECK(probe.build_sensitive());
  CHECK(probe.build_tool_sensitive());
  CHECK(probe.close_sensitive());
  CHECK(!probe.options_sensitive());

  CHECK(probe.activate_file("main.c"));
  flush();
  expect_text(probe.language_label(), "C89", "language");

  probe.activate_build();
  flush();
  CHECK(probe.utility_page() == 0);
  expect_text(probe.status(), "1 note.", "notes");
  int note = -1;
  for (int row = 0; row < probe.note_rows(); ++row) {
    if (probe.note_line(row) == 2)
      note = row;
  }
  if (note < 0)
    std::cerr << "notes " << probe.note_rows() << " status [" << probe.status() << "]\n";
  CHECK(note >= 0);
  if (note >= 0) {
    CHECK(probe.note_text(note).find("from-build") != std::string::npos);
    probe.activate_note(note);
    flush();
  }
  CHECK(probe.editor().current_line() == 2);
  CHECK(probe.editor().edge_column() == 80);

  probe.close_project();
  flush();
  CHECK(probe.file_names().empty());
  CHECK(!probe.build_sensitive());
  CHECK(!probe.build_tool_sensitive());
  CHECK(!probe.close_sensitive());
  CHECK(probe.tool_count() == 0);
  CHECK(probe.note_rows() == 0);

  probe.open_folder(proj.string());
  flush();
  expect_name(probe.file_names(), "main.c", true);
  CHECK(probe.build_sensitive());
  probe.close_project();
  flush();

  probe.open_folder((root / "missing-folder").string());
  flush();
  expect_text(probe.status(), "That folder is missing.", "missing folder");
  CHECK(probe.file_names().empty());

  probe.open_folder(proj.string());
  flush();
  window.reset();
  {
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe restored(*window);
    flush();
    expect_name(restored.file_names(), "main.c", true);
    CHECK(restored.file_rows_visible());
    expect_text(restored.title(), "Code-It - main.c", "restored editor");
    CHECK(restored.build_sensitive());
    CHECK(restored.close_sensitive());
    restored.close_project();
    flush();
    CHECK(restored.file_names().empty());
  }
  window.reset();
  {
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe closed(*window);
    flush();
    CHECK(closed.file_names().empty());
    CHECK(!closed.close_sensitive());
  }
  window.reset();
  {
    const auto ini = root / "code-it" / "code-it.ini";
    std::ofstream(ini) << "[code-it]\nwindow-width=960\nwindow-height=700\n";
    std::ofstream(ini.string() + ".project") << proj.string() << "\n";
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe sided(*window);
    flush();
    expect_name(sided.file_names(), "main.c", true);
    CHECK(sided.file_rows_visible());
    CHECK(sided.build_sensitive());
  }

  flush();
  const int result = suite_test::done("m4-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
