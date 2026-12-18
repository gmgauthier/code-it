/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "main_window.hpp"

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
  bool status_alarm() const
  {
    return window_.ready_.get_use_markup();
  }
  std::string status_label() const
  {
    return window_.ready_.get_label();
  }
  std::string language_label() const
  {
    return window_.language_label_.get_text();
  }
  std::string mode_label() const
  {
    return window_.mode_label_.get_text();
  }
  int pages() const
  {
    return window_.editor_book_.get_n_pages();
  }
  void set_page(int page)
  {
    window_.editor_book_.set_current_page(page);
  }
  bool check_sensitive() const
  {
    return window_.check_item_->get_sensitive();
  }
  bool assemble_sensitive() const
  {
    return window_.assemble_item_->get_sensitive();
  }
  bool debug_sensitive() const
  {
    return window_.debug_item_->get_sensitive();
  }
  void new_file()
  {
    window_.on_new();
  }
  void activate_check()
  {
    window_.check_item_->activate();
  }
  void activate_debug()
  {
    window_.debug_item_->activate();
  }
  void open_path(const std::string& path)
  {
    window_.open_path(path);
  }
  int utility_page() const
  {
    return window_.utility_.get_current_page();
  }
  void set_utility(int page)
  {
    window_.utility_.set_current_page(page);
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

std::vector<std::string> read_lines(const std::filesystem::path& path)
{
  std::vector<std::string> lines;
  std::ifstream in(path);
  std::string line;
  while (std::getline(in, line))
    lines.push_back(line);
  return lines;
}

const char* kDebug = "/* Tools, Debug runs gdb -batch -ex quit on this file. */\n"
                     "#include <stdio.h>\n"
                     "\n"
                     "int main(void)\n"
                     "{\n"
                     "    printf(\"Hello.\\n\");\n"
                     "    return 0;\n"
                     "}\n";

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m130-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  const std::filesystem::path bin = root / "bin";
  const std::filesystem::path log = root / "gdb.log";
  std::filesystem::create_directory(bin);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);
  setenv("CODE_IT_GDB_LOG", log.c_str(), 1);
  unsetenv("CODE_IT_GDB_NOTE");

  const auto source = root / "debug.c";
  {
    std::ofstream out(source);
    out << kDebug;
  }
  const auto listed = std::filesystem::weakly_canonical(source);

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(probe.pages() == 1);
  CHECK(!probe.debug_sensitive());
  CHECK(!probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());
  expect_text(probe.mode_label(), "Traditional", "launch mode");

  probe.open_path(listed.string());
  flush();
  const int source_page = probe.pages() - 1;
  expect_text(probe.language_label(), "C89", "language");
  expect_text(probe.mode_label(), "Traditional", "mode stays");
  CHECK(probe.check_sensitive());
  CHECK(probe.debug_sensitive());
  CHECK(!probe.assemble_sensitive());

  probe.new_file();
  flush();
  CHECK(!probe.debug_sensitive());
  probe.set_page(source_page);
  flush();
  CHECK(probe.debug_sensitive());

  setenv("PATH", bin.c_str(), 1);
  std::filesystem::remove(log);
  probe.set_utility(1);
  probe.activate_debug();
  flush();
  expect_text(probe.status(), "That tool could not be run.", "missing gdb");
  CHECK(probe.status_alarm());
  CHECK(probe.status_label().find("weight=\"bold\"") != std::string::npos);
  CHECK(probe.status_label().find("foreground=\"#a40000\"") != std::string::npos);
  CHECK(!std::filesystem::exists(log));

  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "check after missing");
  CHECK(!probe.status_alarm());
  CHECK(probe.note_rows() == 0);
  CHECK(probe.check_sensitive());
  CHECK(probe.utility_page() == 0);
  CHECK(!std::filesystem::exists(log));
  CHECK(!probe.assemble_sensitive());

  {
    std::ofstream tool(bin / "gdb");
    tool << "#!/bin/sh\n"
            "if [ -n \"$CODE_IT_GDB_LOG\" ]; then\n"
            "  printf '%s\\n' \"$@\" > \"$CODE_IT_GDB_LOG\"\n"
            "fi\n"
            "if [ -n \"$CODE_IT_GDB_NOTE\" ]; then\n"
            "  printf '%s\\n' \"debug.c:4: stop\"\n"
            "fi\n"
            "exit 0\n";
  }
  std::filesystem::permissions(bin / "gdb", std::filesystem::perms::owner_all);

  probe.set_utility(1);
  probe.activate_debug();
  flush();
  expect_text(probe.status(), "Done.", "gdb ran");
  CHECK(!probe.status_alarm());
  CHECK(probe.note_rows() == 0);
  CHECK(probe.utility_page() == 0);
  const auto args = read_lines(log);
  CHECK(args.size() == 4);
  CHECK(args[0] == "-batch");
  CHECK(args[1] == "-ex");
  CHECK(args[2] == "quit");
  CHECK(args[3] == listed.string());
  for (const auto& arg : args) {
    CHECK(arg != "--remote");
    CHECK(arg.find("gdbserver") == std::string::npos);
  }

  setenv("CODE_IT_GDB_NOTE", "1", 1);
  probe.set_utility(1);
  probe.activate_debug();
  flush();
  expect_text(probe.status(), "1 note.", "gdb note");
  CHECK(probe.note_rows() == 1);
  CHECK(probe.note_line(0) == 4);
  expect_text(probe.note_text(0), "debug.c:4: stop", "note text");
  CHECK(probe.utility_page() == 0);
  expect_text(probe.mode_label(), "Traditional", "mode after debug");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());

  return 0;
}
