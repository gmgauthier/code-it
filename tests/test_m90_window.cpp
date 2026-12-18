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
  void choose_st()
  {
    window_.st_item_->set_active(true);
  }
  void choose_amiga()
  {
    window_.amiga_item_->set_active(true);
  }
  void choose_macintosh()
  {
    window_.mac_item_->set_active(true);
  }
  void choose_8086()
  {
    window_.pc_item_->set_active(true);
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

bool has_note(const codeit::UiProbe& probe, int line, const char* message)
{
  for (int row = 0; row < probe.note_rows(); ++row) {
    if (probe.note_line(row) == line && probe.note_text(row) == message)
      return true;
  }
  return false;
}

void expect_note(codeit::UiProbe& probe, const char* what, int line, const char* message)
{
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "1 note.", what);
  CHECK(probe.note_rows() == 1);
  if (!has_note(probe, line, message))
    std::cerr << what << " missing line " << line << " [" << message << "]\n";
  CHECK(has_note(probe, line, message));
}

void expect_done(codeit::UiProbe& probe, const char* what)
{
  probe.set_utility(1);
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", what);
  CHECK(probe.note_rows() == 0);
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m90-win-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  {
    std::ofstream(root / "pair.c") << "struct Pair { char a; char b; };\n";
    std::ofstream(root / "gst.c") << "struct Pair { char a; char b; };\n"
                                     "#pragma gst\n";
    std::ofstream(root / "spaced.c") << "  #  pragma   gst  \n"
                                        "struct Pair { char a; char b; };\n";
    std::ofstream(root / "upper.c") << "#pragma GST\n"
                                       "struct Pair { char a; char b; };\n";
    std::ofstream(root / "extra.c") << "#pragma gst extra\n"
                                       "struct Pair { char a; char b; };\n";
    std::ofstream(root / "one.c") << "#pragma gst\n"
                                     "struct One { int a; };\n";
    std::ofstream(root / "far.c") << "#pragma gst\n"
                                     "char far *p;\n";
    std::ofstream(root / "chip.c") << "#pragma gst\n"
                                      "__chip char buf;\n";
    std::ofstream(root / "store.c") << "#pragma gst\n"
                                       "char *p;\n"
                                       "int n = p;\n";
    std::ofstream(root / "flags.c") << "#pragma gst\n"
                                       "char *p;\n"
                                       "void mark(void)\n"
                                       "{\n"
                                       "    p = p | 0x80000000;\n"
                                       "}\n";
    std::ofstream(root / "pair.h") << "#pragma gst\n"
                                      "struct Pair { char a; char b; };\n";
  }

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();

  expect_text(probe.mode_label(), "Traditional", "launch");
  CHECK(!probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());

  probe.open_path((root / "pair.c").string());
  flush();
  expect_text(probe.language_label(), "C89", "pair language");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());
  expect_note(probe, "default pair", 1, "That struct's size differs.");

  probe.open_path((root / "gst.c").string());
  flush();
  expect_text(probe.language_label(), "C89", "gst language");
  const int gst_page = probe.pages() - 1;
  expect_done(probe, "pragma below the struct");

  probe.open_path((root / "spaced.c").string());
  flush();
  expect_done(probe, "spaced pragma");

  probe.open_path((root / "upper.c").string());
  flush();
  expect_note(probe, "uppercase", 2, "That struct's size differs.");

  probe.open_path((root / "extra.c").string());
  flush();
  expect_note(probe, "extra word", 2, "That struct's size differs.");

  probe.open_path((root / "one.c").string());
  flush();
  expect_note(probe, "gst int", 2, "That struct's size differs.");

  probe.open_path((root / "far.c").string());
  flush();
  const int far_page = probe.pages() - 1;
  expect_note(probe, "far on st", 2, "That needs the 8086.");

  probe.open_path((root / "chip.c").string());
  flush();
  const int chip_page = probe.pages() - 1;
  expect_note(probe, "chip on st", 2, "That needs the Amiga.");

  probe.open_path((root / "store.c").string());
  flush();
  expect_note(probe, "pointer in int", 3, "A pointer does not fit in an int.");

  probe.open_path((root / "pair.h").string());
  flush();
  expect_text(probe.language_label(), "C89", "header language");
  expect_done(probe, "header pragma");

  probe.set_page(gst_page);
  flush();
  probe.choose_sixteen_bit();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "st pin");
  expect_text(probe.language_label(), "C89", "language stays");
  CHECK(!probe.assemble_sensitive());
  expect_done(probe, "st pin");

  probe.choose_amiga();
  flush();
  expect_text(probe.mode_label(), "16-bit · Amiga", "amiga pin");
  expect_note(probe, "amiga ignores gst", 1, "That struct's size differs.");

  probe.set_page(chip_page);
  flush();
  expect_done(probe, "chip on amiga");

  probe.set_page(gst_page);
  flush();
  probe.choose_macintosh();
  flush();
  expect_text(probe.mode_label(), "16-bit · Macintosh", "mac pin");
  expect_note(probe, "mac ignores gst", 1, "That struct's size differs.");

  probe.open_path((root / "flags.c").string());
  flush();
  expect_note(probe, "mac high byte", 5, "That uses the high byte of a pointer.");

  probe.set_page(gst_page);
  flush();
  probe.choose_8086();
  flush();
  expect_text(probe.mode_label(), "16-bit · 8086", "8086 pin");
  expect_note(probe, "8086 ignores gst", 1, "That struct's size differs.");

  probe.set_page(far_page);
  flush();
  expect_done(probe, "far on 8086");

  probe.set_page(chip_page);
  flush();
  expect_note(probe, "chip on 8086", 2, "That needs the Amiga.");

  probe.choose_st();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "back to st");
  probe.set_page(gst_page);
  flush();
  expect_done(probe, "st again");
  probe.set_page(far_page);
  flush();
  expect_note(probe, "far on st again", 2, "That needs the 8086.");

  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "traditional");
  probe.set_page(gst_page);
  flush();
  expect_text(probe.language_label(), "C89", "traditional language");
  expect_done(probe, "traditional gst");
  CHECK(!probe.assemble_sensitive());

  flush();
  const int result = suite_test::done("m90-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
