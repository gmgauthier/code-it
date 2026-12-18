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
  bool check_sensitive() const
  {
    return window_.check_item_->get_sensitive();
  }
  bool assemble_sensitive() const
  {
    return window_.assemble_item_->get_sensitive();
  }
  void choose_sixteen_bit()
  {
    window_.sixteen_bit_item_->set_active(true);
  }
  void choose_macintosh()
  {
    window_.mac_item_->set_active(true);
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

std::string read_bytes(const std::filesystem::path& path)
{
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), {});
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m52-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  const std::filesystem::path bin = root / "bin";
  const std::filesystem::path vasm_log = root / "vasm.log";
  const std::filesystem::path mac_log = root / "macstream.log";
  std::filesystem::create_directory(bin);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);
  setenv("CODE_IT_VASM_LOG", vasm_log.c_str(), 1);
  setenv("CODE_IT_MACSTREAM_LOG", mac_log.c_str(), 1);

  const auto source = root / "hello.s68";
  {
    std::ofstream out(source);
    out << "        move.l  ThePort(A5),a0\n"
           "        _GetNewWindow\n"
           "        rts\n"
           "ThePort ds.l    1\n";
  }
  const auto listed = std::filesystem::weakly_canonical(source);
  const auto image = listed.parent_path() / "hello.binraw";
  const auto packed = listed.parent_path() / "hello.bin";
  const std::string macbinary("\0MacBin", 7);

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  CHECK(!probe.assemble_sensitive());
  CHECK(!probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "launch mode");

  probe.open_path(listed.string());
  flush();
  expect_text(probe.language_label(), "68000", "language");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());

  probe.choose_sixteen_bit();
  probe.choose_macintosh();
  flush();
  expect_text(probe.mode_label(), "16-bit · Macintosh", "mac");
  CHECK(probe.assemble_sensitive());
  CHECK(probe.check_sensitive());

  setenv("PATH", bin.c_str(), 1);
  std::filesystem::remove(vasm_log);
  std::filesystem::remove(mac_log);
  probe.set_utility(1);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "That tool could not be run.", "missing vasm");
  CHECK(probe.status_alarm());
  CHECK(probe.status_label().find("weight=\"bold\"") != std::string::npos);
  CHECK(!std::filesystem::exists(vasm_log));
  CHECK(!std::filesystem::exists(image));
  CHECK(!std::filesystem::exists(packed));

  {
    std::ofstream tool(bin / "vasmm68k_mot");
    tool << "#!/bin/sh\n"
            "if [ -n \"$CODE_IT_VASM_LOG\" ]; then\n"
            "  printf '%s\\n' \"$@\" > \"$CODE_IT_VASM_LOG\"\n"
            "fi\n"
            "out=\n"
            "prev=\n"
            "for arg in \"$@\"; do\n"
            "  if [ \"$prev\" = \"-o\" ]; then out=$arg; fi\n"
            "  prev=$arg\n"
            "done\n"
            "if [ -n \"$out\" ]; then printf 'raw' > \"$out\"; fi\n"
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
  CHECK(probe.utility_page() == 0);

  std::filesystem::remove(vasm_log);
  probe.set_utility(1);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "That tool could not be run.", "missing macstream");
  CHECK(probe.status_alarm());
  CHECK(!std::filesystem::exists(image));
  CHECK(!std::filesystem::exists(packed));
  CHECK(!std::filesystem::exists(mac_log));
  const auto vasm_only = read_lines(vasm_log);
  CHECK(has_line(vasm_only, "-Fbin"));
  CHECK(has_line(vasm_only, image.string()));
  CHECK(has_line(vasm_only, listed.string()));

  {
    std::ofstream tool(bin / "macstream");
    tool << "#!/bin/sh\n"
            "if [ -n \"$CODE_IT_MACSTREAM_LOG\" ]; then\n"
            "  printf '%s\\n' \"$@\" > \"$CODE_IT_MACSTREAM_LOG\"\n"
            "fi\n"
            "if [ -n \"$CODE_IT_MACSTREAM_FAIL\" ]; then\n"
            "  last=\n"
            "  for arg in \"$@\"; do last=$arg; done\n"
            "  printf '%s\\n' \"$last:1: wrap failed\"\n"
            "  exit 1\n"
            "fi\n"
            "printf '\\000MacBin'\n"
            "exit 0\n";
  }
  std::filesystem::permissions(bin / "macstream", std::filesystem::perms::owner_all);

  std::filesystem::remove(vasm_log);
  std::filesystem::remove(mac_log);
  probe.set_utility(1);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "Done.", "macbinary");
  CHECK(!probe.status_alarm());
  CHECK(probe.note_rows() == 0);
  CHECK(!std::filesystem::exists(image));
  CHECK(std::filesystem::exists(packed));
  CHECK(read_bytes(packed) == macbinary);
  const auto wrapped = read_lines(mac_log);
  CHECK(has_line(wrapped, "-d"));
  CHECK(has_line(wrapped, image.string()));
  const auto vasm_ok = read_lines(vasm_log);
  CHECK(has_line(vasm_ok, "-Fbin"));

  std::filesystem::remove(packed);
  std::filesystem::remove(mac_log);
  setenv("CODE_IT_VASM_FAIL", "1", 1);
  probe.set_utility(1);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "1 note.", "vasm note");
  CHECK(probe.note_rows() == 1);
  CHECK(probe.note_line(0) == 2);
  expect_text(probe.note_text(0), listed.string() + ":2: error 1: bad", "vasm text");
  CHECK(!std::filesystem::exists(image));
  CHECK(!std::filesystem::exists(packed));
  CHECK(!std::filesystem::exists(mac_log));

  unsetenv("CODE_IT_VASM_FAIL");
  setenv("CODE_IT_MACSTREAM_FAIL", "1", 1);
  std::filesystem::remove(vasm_log);
  probe.set_utility(1);
  probe.activate_assemble();
  flush();
  expect_text(probe.status(), "1 note.", "macstream note");
  CHECK(probe.note_rows() == 1);
  CHECK(probe.note_line(0) == 1);
  expect_text(probe.note_text(0), image.string() + ":1: wrap failed", "macstream text");
  CHECK(!std::filesystem::exists(image));
  CHECK(!std::filesystem::exists(packed));
  CHECK(std::filesystem::exists(mac_log));

  flush();
  const int result = suite_test::done("m52-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
