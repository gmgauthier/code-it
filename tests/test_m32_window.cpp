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
  void choose_traditional()
  {
    window_.traditional_item_->set_active(true);
  }
  void choose_sixteen_bit()
  {
    window_.sixteen_bit_item_->set_active(true);
  }
  void choose_amiga()
  {
    window_.amiga_item_->set_active(true);
  }
  void new_file()
  {
    window_.on_new();
  }
  void activate_check()
  {
    window_.check_item_->activate();
  }
  void activate_assemble()
  {
    window_.assemble_item_->activate();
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
  int current_line() const
  {
    return window_.current()->editor->current_line();
  }
  void activate_note(int row)
  {
    const auto iter = window_.notes_->children()[static_cast<std::size_t>(row)];
    window_.note_list_.row_activated(window_.notes_->get_path(iter),
                                     *window_.note_list_.get_column(0));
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

bool has_line(const std::vector<std::string>& lines, const std::string& want)
{
  for (const auto& line : lines) {
    if (line == want)
      return true;
  }
  return false;
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m32-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  const std::filesystem::path bin = root / "bin";
  const std::filesystem::path log = root / "vasm.log";
  std::filesystem::create_directory(bin);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);
  setenv("CODE_IT_VASM_LOG", log.c_str(), 1);

  const auto source = root / "hello.s68";
  {
    std::ofstream out(source);
    out << "        nop\n        nop\n        rts\n        end\n";
  }
  const auto listed = std::filesystem::weakly_canonical(source);

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(!probe.assemble_sensitive());
  CHECK(!probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "launch mode");

  probe.open_path(listed.string());
  flush();
  const int source_page = probe.pages() - 1;
  expect_text(probe.language_label(), "68000", "language");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());

  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "st");
  CHECK(probe.assemble_sensitive());
  CHECK(probe.check_sensitive());

  setenv("PATH", bin.c_str(), 1);
  std::filesystem::remove(log);
  probe.set_utility(1);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "That tool could not be run.", "missing vasm");
  CHECK(probe.status_alarm());
  CHECK(probe.status_label().find("weight=\"bold\"") != std::string::npos);
  CHECK(probe.status_label().find("foreground=\"#a40000\"") != std::string::npos);
  CHECK(!std::filesystem::exists(log));

  {
    std::ofstream tool(bin / "vasmm68k_mot");
    tool << "#!/bin/sh\n"
            "if [ -n \"$CODE_IT_VASM_LOG\" ]; then\n"
            "  printf '%s\\n' \"$@\" > \"$CODE_IT_VASM_LOG\"\n"
            "fi\n"
            "if [ -n \"$CODE_IT_VASM_FAIL\" ]; then\n"
            "  last=\n"
            "  for arg in \"$@\"; do last=$arg; done\n"
            "  printf '%s\\n' \"$last:2: error 1: bad\"\n"
            "  exit 1\n"
            "fi\n"
            "exit 0\n";
  }
  std::filesystem::permissions(bin / "vasmm68k_mot", std::filesystem::perms::owner_all);

  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "check after missing");
  CHECK(!probe.status_alarm());
  CHECK(probe.note_rows() == 0);
  CHECK(probe.check_sensitive());
  CHECK(probe.utility_page() == 0);

  unsetenv("CODE_IT_VASM_FAIL");
  std::filesystem::remove(log);
  probe.set_utility(1);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "Done.", "tos assemble");
  const auto tos = read_lines(log);
  CHECK(has_line(tos, "-Ftos"));
  CHECK(has_line(tos, (listed.parent_path() / "hello.tos").string()));
  CHECK(has_line(tos, listed.string()));

  probe.choose_amiga();
  flush();
  expect_text(probe.mode_label(), "16-bit · Amiga", "amiga");
  CHECK(probe.assemble_sensitive());
  std::filesystem::remove(log);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "Done.", "hunk assemble");
  const auto hunk = read_lines(log);
  CHECK(has_line(hunk, "-Fhunk"));
  CHECK(has_line(hunk, (listed.parent_path() / "hello.o").string()));
  CHECK(has_line(hunk, listed.string()));

  setenv("CODE_IT_VASM_FAIL", "1", 1);
  probe.set_utility(1);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "1 note.", "vasm note");
  CHECK(probe.note_rows() == 1);
  CHECK(probe.note_line(0) == 2);
  expect_text(probe.note_text(0), listed.string() + ":2: error 1: bad", "note text");
  CHECK(probe.current_line() == 1);
  probe.activate_note(0);
  flush();
  CHECK(probe.current_line() == 2);

  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "check after vasm");
  CHECK(probe.note_rows() == 0);
  CHECK(probe.check_sensitive());

  probe.choose_traditional();
  flush();
  CHECK(!probe.assemble_sensitive());
  CHECK(probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "back");

  probe.choose_sixteen_bit();
  flush();
  probe.new_file();
  flush();
  expect_text(probe.language_label(), "68000", "new 16-bit");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());

  probe.set_page(source_page);
  flush();
  CHECK(probe.assemble_sensitive());
  CHECK(probe.check_sensitive());

  flush();
  const int result = suite_test::done("m32-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
