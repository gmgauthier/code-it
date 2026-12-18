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
  int pages() const
  {
    return window_.editor_book_.get_n_pages();
  }
  void open_path(const std::string& path)
  {
    window_.open_path(path);
  }
  void open_folder(const std::string& path)
  {
    window_.open_folder(path);
  }
  int file_count() const
  {
    return static_cast<int>(window_.files_->children().size());
  }
  std::string file_name(int row) const
  {
    const Glib::ustring name =
        (*window_.files_->children()[static_cast<std::size_t>(row)])[window_.file_columns_.name];
    return std::string(name);
  }
  bool file_directory(int row) const
  {
    return (*window_.files_
                 ->children()[static_cast<std::size_t>(row)])[window_.file_columns_.directory];
  }
  int child_count(int row) const
  {
    auto parent = window_.files_->children()[static_cast<std::size_t>(row)];
    return static_cast<int>(parent->children().size());
  }
  std::string child_name(int row, int child) const
  {
    auto parent = window_.files_->children()[static_cast<std::size_t>(row)];
    const Glib::ustring name =
        (*parent->children()[static_cast<std::size_t>(child)])[window_.file_columns_.name];
    return std::string(name);
  }
  std::string child_path(int row, int child) const
  {
    auto parent = window_.files_->children()[static_cast<std::size_t>(row)];
    const Glib::ustring path =
        (*parent->children()[static_cast<std::size_t>(child)])[window_.file_columns_.path];
    return std::string(path);
  }
  void activate_child(int row, int child)
  {
    auto parent = window_.files_->children()[static_cast<std::size_t>(row)];
    auto iter = parent->children()[static_cast<std::size_t>(child)];
    window_.file_list_.row_activated(window_.files_->get_path(iter),
                                     *window_.file_list_.get_column(0));
  }
  void activate_file(int row)
  {
    auto iter = window_.files_->children()[static_cast<std::size_t>(row)];
    window_.file_list_.row_activated(window_.files_->get_path(iter),
                                     *window_.file_list_.get_column(0));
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

void expect_resources(const codeit::UiProbe& probe, int row, const char* what)
{
  CHECK(probe.child_count(row) == 4);
  expect_text(probe.child_name(row, 0), "CODE 0 Start", what);
  expect_text(probe.child_name(row, 1), "CODE 1 More", what);
  expect_text(probe.child_name(row, 2), "MENU -1", what);
  expect_text(probe.child_name(row, 3), "STR 128 Hello", what);
  CHECK(probe.child_path(row, 2).empty());
}

}  // namespace

int main(int argc, char** argv)
{
  if (argc < 2)
    return 1;
  const std::filesystem::path examples(argv[1]);
  const std::filesystem::path sample = examples / "sixteen-bit" / "demo.bin";
  const std::filesystem::path atr = examples / "eight-bit" / "dos.atr";
  const std::filesystem::path d64 = examples / "eight-bit" / "disk.d64";
  const std::filesystem::path dsk = examples / "eight-bit" / "catalog.dsk";

  char tmpl[] = "/tmp/code-it-m120-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  const auto proj = root / "proj";
  std::filesystem::create_directory(proj);
  std::filesystem::copy_file(sample, proj / "demo.bin");
  std::filesystem::copy_file(atr, proj / "dos.atr");
  std::filesystem::copy_file(d64, proj / "disk.d64");
  std::filesystem::copy_file(dsk, proj / "catalog.dsk");
  std::ofstream(proj / "hello.c") << "int main(){return 0;}\n";
  std::ofstream(proj / "other.c") << "int ready(){return 1;}\n";
  {
    std::ofstream out(proj / "note.bin", std::ios::binary);
    out << '\0' << "hi\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  const int pages = probe.pages();
  expect_text(probe.mode_label(), "Traditional", "launch");
  expect_text(probe.language_label(), "Plain", "launch language");

  probe.open_path(sample.string());
  flush();
  CHECK(probe.pages() == pages);
  expect_text(probe.language_label(), "Plain", "language stays");
  expect_text(probe.mode_label(), "Traditional", "mode stays");
  expect_text(probe.status(), "4 resources.", "status");
  CHECK(probe.file_count() == 1);
  expect_text(probe.file_name(0), "demo.bin", "file");
  CHECK(probe.file_directory(0));
  expect_resources(probe, 0, "open");

  probe.activate_child(0, 2);
  flush();
  CHECK(probe.pages() == pages);

  probe.open_path((proj / "hello.c").string());
  flush();
  CHECK(probe.pages() == pages + 1);
  expect_text(probe.language_label(), "C89", "hello.c");
  CHECK(probe.file_count() == 1);

  probe.open_path((proj / "note.bin").string());
  flush();
  CHECK(probe.pages() == pages + 2);
  expect_text(probe.language_label(), "Plain", "note.bin");

  probe.open_path(atr.string());
  flush();
  CHECK(probe.pages() == pages + 2);
  expect_text(probe.mode_label(), "Traditional", "atr mode");
  expect_text(probe.status(), "2 names.", "atr");
  CHECK(probe.file_count() == 1);
  expect_text(probe.file_name(0), "dos.atr", "atr file");
  expect_text(probe.child_name(0, 0), "HELLO.BAS", "atr hello");
  expect_text(probe.child_name(0, 1), "NOTES.TXT", "atr notes");
  probe.activate_child(0, 0);
  flush();
  CHECK(probe.pages() == pages + 2);

  probe.open_path(d64.string());
  flush();
  expect_text(probe.status(), "2 names.", "d64");
  expect_text(probe.file_name(0), "disk.d64", "d64 file");
  expect_text(probe.child_name(0, 0), "HELLO", "d64 hello");
  expect_text(probe.child_name(0, 1), "notes", "d64 notes");

  probe.open_path(dsk.string());
  flush();
  expect_text(probe.status(), "2 names.", "dsk");
  expect_text(probe.file_name(0), "catalog.dsk", "dsk file");
  expect_text(probe.child_name(0, 0), "HELLO", "dsk hello");
  expect_text(probe.child_name(0, 1), "STARTUP", "dsk startup");
  CHECK(probe.pages() == pages + 2);

  probe.open_folder(proj.string());
  flush();
  expect_text(probe.status(), "Ready", "folder");
  CHECK(probe.file_count() == 7);
  expect_text(probe.file_name(0), "catalog.dsk", "folder dsk");
  expect_text(probe.child_name(0, 1), "STARTUP", "folder startup");
  expect_text(probe.file_name(1), "demo.bin", "folder bin");
  CHECK(probe.file_directory(1));
  expect_resources(probe, 1, "folder");
  expect_text(probe.file_name(2), "disk.d64", "folder d64");
  expect_text(probe.child_name(2, 1), "notes", "folder notes");
  expect_text(probe.file_name(3), "dos.atr", "folder atr");
  expect_text(probe.child_name(3, 0), "HELLO.BAS", "folder hello");
  expect_text(probe.file_name(4), "hello.c", "folder c");
  CHECK(!probe.file_directory(4));
  expect_text(probe.file_name(5), "note.bin", "folder note");
  expect_text(probe.file_name(6), "other.c", "folder other");

  const int before = probe.pages();
  probe.activate_child(1, 0);
  flush();
  CHECK(probe.pages() == before);

  probe.activate_file(6);
  flush();
  CHECK(probe.pages() == before + 1);
  expect_text(probe.language_label(), "C89", "opened from folder");

  probe.open_path((proj / "demo.bin").string());
  flush();
  CHECK(probe.file_count() == 7);
  expect_text(probe.status(), "4 resources.", "project catalog");
  expect_text(probe.file_name(0), "catalog.dsk", "project kept");
  expect_resources(probe, 1, "project bin");
  CHECK(probe.pages() == before + 1);

  probe.open_path(sample.string());
  flush();
  CHECK(probe.file_count() == 8);
  expect_text(probe.file_name(0), "catalog.dsk", "external keeps project");
  expect_text(probe.file_name(7), "demo.bin", "appended catalog");
  expect_resources(probe, 7, "appended");
  expect_text(probe.status(), "4 resources.", "external catalog");
  CHECK(probe.pages() == before + 1);

  flush();
  const int result = suite_test::done("m120-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
