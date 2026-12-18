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
  bool assemble_sensitive() const
  {
    return window_.assemble_item_->get_sensitive();
  }
  void choose_traditional()
  {
    window_.traditional_item_->set_active(true);
  }
  void choose_eight_bit()
  {
    window_.eight_bit_item_->set_active(true);
  }
  void choose_sixteen_bit()
  {
    window_.sixteen_bit_item_->set_active(true);
  }
  void choose_atari()
  {
    window_.atari_item_->set_active(true);
  }
  void choose_commodore()
  {
    window_.commodore_item_->set_active(true);
  }
  void choose_apple()
  {
    window_.apple_item_->set_active(true);
  }
  void choose_amiga()
  {
    window_.amiga_item_->set_active(true);
  }
  void choose_st()
  {
    window_.st_item_->set_active(true);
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

void expect_notes(codeit::UiProbe& probe, const char* what, const char* status, int first, int last,
                  const char* message)
{
  probe.activate_check();
  flush();
  expect_text(probe.status(), status, what);
  const int count = last - first + 1;
  if (probe.note_rows() != count)
    std::cerr << what << " rows " << probe.note_rows() << " want " << count << "\n";
  CHECK(probe.note_rows() == count);
  for (int line = first; line <= last; ++line) {
    if (!has_note(probe, line, message))
      std::cerr << what << " missing line " << line << " [" << message << "]\n";
    CHECK(has_note(probe, line, message));
  }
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
      {"traditional/hello.c", "C89", codeit::Language::C89, true, "int", codeit::kStyleKeyword},
      {"traditional/debug.c", "C89", codeit::Language::C89, true, "int", codeit::kStyleKeyword},
      {"traditional/carets.c", "C89", codeit::Language::C89, true, "int", codeit::kStyleKeyword},
      {"traditional/minimap.c", "C89", codeit::Language::C89, true, "int", codeit::kStyleKeyword},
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
      {"eight-bit/hello.act", "Action!", codeit::Language::Action, true, "PROC",
       codeit::kStyleKeyword},
      {"eight-bit/hello.cb2", "Commodore BASIC", codeit::Language::Cbm2, true, "PRINT",
       codeit::kStyleKeyword},
      {"eight-bit/hello.prg", "Commodore BASIC", codeit::Language::Cbm2, true, "PRINT",
       codeit::kStyleKeyword},
      {"eight-bit/hello.aps", "Applesoft", codeit::Language::Applesoft, true, "PRINT",
       codeit::kStyleKeyword},
      {"eight-bit/hello.apt", "Applesoft", codeit::Language::Applesoft, true,
       "COLOR=", codeit::kStyleKeyword},
      {"eight-bit/hello.abt", "Atari BASIC", codeit::Language::AtariBasic, true, "PRINT",
       codeit::kStyleKeyword},
      {"eight-bit/hello.tbx", "Turbo-BASIC XL", codeit::Language::TurboBasic, true, "WHILE",
       codeit::kStyleKeyword},
      {"eight-bit/hello.tbt", "Turbo-BASIC XL", codeit::Language::TurboBasic, true, "WHILE",
       codeit::kStyleKeyword},
      {"eight-bit/hello.cb35", "BASIC 3.5", codeit::Language::Cbm35, true, "ELSE",
       codeit::kStyleKeyword},
      {"eight-bit/hello.cb7", "BASIC 7.0", codeit::Language::Cbm7, true, "SPRITE",
       codeit::kStyleKeyword},
      {"sixteen-bit/hello.s68", "68000", codeit::Language::M68000, true, "move.l",
       codeit::kStyleKeyword},
      {"sixteen-bit/cpu.s68", "68000", codeit::Language::M68000, true, "movec",
       codeit::kStyleKeyword},
      {"sixteen-bit/linea.s68", "68000", codeit::Language::M68000, true, "rts",
       codeit::kStyleKeyword},
      {"sixteen-bit/mac-flags.c", "C89", codeit::Language::C89, true, "char",
       codeit::kStyleKeyword},
      {"sixteen-bit/gst.c", "C89", codeit::Language::C89, true, "char", codeit::kStyleKeyword},
      {"sixteen-bit/demo.r", "RMaker", codeit::Language::RMaker, false, "Type",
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
  int flags_page = -1;
  int act_page = -1;
  int gst_page = -1;
  for (const auto& sample : samples) {
    open_sample(probe, examples / sample.file, sample);
    if (std::string(sample.file) == "sixteen-bit/demo.r") {
      expect_styled(probe, "* Macintosh", codeit::kStyleComment, "demo comment");
      expect_styled(probe, "indented star", codeit::kStyleComment, "demo indented");
      expect_styled(probe, "Demo.rsrc", codeit::kStyleHeading, "demo file");
      expect_styled(probe, "MENU", codeit::kStyleKeyword, "demo menu");
      expect_styled(probe, "STR#", codeit::kStyleKeyword, "demo str");
      expect_styled(probe, "GNRL", codeit::kStyleKeyword, "demo gnrl");
      expect_styled(probe, ".H", codeit::kStylePreprocessor, "demo hex");
      expect_styled(probe, ".P", codeit::kStylePreprocessor, "demo pascal");
      expect_styled(probe, ".S", codeit::kStylePreprocessor, "demo c dir");
      expect_styled(probe, "Code-It", codeit::kStyleString, "demo pascal text");
      expect_styled(probe, "C string", codeit::kStyleString, "demo c text");
      expect_styled(probe, "5880", codeit::kStyleNumber, "demo hex number");
      expect_styled(probe, "$80", codeit::kStyleNumber, "demo dollar");
      expect_styled(probe, "-1", codeit::kStyleNumber, "demo negative");
      expect_styled(probe, "About", codeit::kStyleDefault, "demo data");
      expect_styled(probe, "Hello", codeit::kStyleDefault, "demo hello");
      CHECK(!probe.check_sensitive());
    }
    const int page = probe.pages() - 1;
    if (std::string(sample.file) == "traditional/hello.c")
      c_page = page;
    if (std::string(sample.file) == "eight-bit/greet.aba")
      aba_page = page;
    if (std::string(sample.file) == "sixteen-bit/mac-flags.c")
      flags_page = page;
    if (std::string(sample.file) == "eight-bit/hello.act")
      act_page = page;
    if (std::string(sample.file) == "sixteen-bit/gst.c")
      gst_page = page;
  }
  CHECK(act_page > 0);
  CHECK(gst_page > flags_page);
  CHECK(c_page > 0);
  CHECK(aba_page > c_page);
  CHECK(flags_page > aba_page);

  probe.set_page(c_page);
  flush();
  expect_text(probe.language_label(), "C89", "back to c");
  CHECK(probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "mode after c");

  probe.set_page(aba_page);
  flush();
  expect_text(probe.language_label(), "Atari BASIC", "back to aba");
  CHECK(probe.check_sensitive());
  expect_text(probe.mode_label(), "Traditional", "mode after aba");

  probe.choose_sixteen_bit();
  probe.choose_macintosh();
  flush();
  expect_text(probe.mode_label(), "16-bit · Macintosh", "mac pin");

  probe.open_path((examples / "sixteen-bit" / "mac.s68").string());
  flush();
  expect_text(probe.language_label(), "68000", "mac.s68");
  CHECK(probe.check_sensitive());
  CHECK(probe.assemble_sensitive());
  const int mac_page = probe.pages() - 1;
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "mac.s68");
  CHECK(probe.note_rows() == 0);

  probe.open_path((examples / "sixteen-bit" / "mac-app.s68").string());
  flush();
  expect_text(probe.language_label(), "68000", "mac-app.s68");
  CHECK(probe.check_sensitive());
  CHECK(probe.assemble_sensitive());
  const int app_page = probe.pages() - 1;
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "mac-app.s68");
  CHECK(probe.note_rows() == 0);

  probe.set_page(flags_page);
  flush();
  expect_notes(probe, "mac-flags.c", "1 note.", 6, 6, "That uses the high byte of a pointer.");

  probe.open_path((examples / "sixteen-bit" / "mac-traps.s68").string());
  flush();
  expect_notes(probe, "mac-traps.s68", "7 notes.", 3, 9, "Unknown mnemonic.");

  probe.open_path((examples / "sixteen-bit" / "mac-a5.s68").string());
  flush();
  const int a5_page = probe.pages() - 1;
  expect_notes(probe, "mac-a5.s68", "7 notes.", 3, 9, "That needs A5.");

  probe.open_path((examples / "sixteen-bit" / "mac-macro.s68").string());
  flush();
  expect_notes(probe, "mac-macro.s68", "1 note.", 2, 2, "Unchecked.");

  probe.set_page(mac_page);
  flush();
  probe.choose_amiga();
  flush();
  expect_text(probe.mode_label(), "16-bit · Amiga", "amiga pin");
  CHECK(probe.assemble_sensitive());
  expect_notes(probe, "mac.s68 amiga", "8 notes.", 4, 11, "Unknown mnemonic.");
  CHECK(!has_note(probe, 12, "That needs A5."));

  probe.set_page(a5_page);
  flush();
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "mac-a5.s68 amiga");
  CHECK(probe.note_rows() == 0);

  probe.set_page(app_page);
  flush();
  expect_notes(probe, "mac-app.s68 amiga", "1 note.", 5, 5, "Unknown mnemonic.");

  probe.set_page(flags_page);
  flush();
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "mac-flags.c amiga");
  CHECK(probe.note_rows() == 0);

  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "mode after mac");

  probe.set_page(gst_page);
  flush();
  expect_text(probe.language_label(), "C89", "gst.c");
  probe.choose_sixteen_bit();
  probe.choose_st();
  flush();
  expect_text(probe.mode_label(), "16-bit · Atari ST", "gst st");
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "gst st");
  CHECK(probe.note_rows() == 0);
  probe.choose_amiga();
  flush();
  expect_notes(probe, "gst amiga", "1 note.", 4, 4, "That struct's size differs.");
  probe.choose_macintosh();
  flush();
  expect_notes(probe, "gst mac", "1 note.", 4, 4, "That struct's size differs.");
  probe.choose_8086();
  flush();
  expect_notes(probe, "gst 8086", "1 note.", 4, 4, "That struct's size differs.");
  probe.choose_st();
  flush();
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "gst st again");
  CHECK(probe.note_rows() == 0);
  probe.choose_traditional();
  flush();
  expect_text(probe.mode_label(), "Traditional", "mode after gst");
  expect_text(probe.language_label(), "C89", "gst language stays");

  probe.set_page(act_page);
  flush();
  expect_text(probe.language_label(), "Action!", "hello.act");
  CHECK(probe.check_sensitive());
  CHECK(!probe.assemble_sensitive());
  probe.choose_eight_bit();
  flush();
  expect_text(probe.mode_label(), "8-bit · Atari", "effectus pin");
  CHECK(probe.assemble_sensitive());
  probe.choose_commodore();
  flush();
  CHECK(!probe.assemble_sensitive());
  probe.choose_apple();
  flush();
  CHECK(!probe.assemble_sensitive());
  probe.choose_atari();
  flush();
  CHECK(probe.assemble_sensitive());
  probe.activate_check();
  flush();
  expect_text(probe.status(), "Done.", "hello.act");
  CHECK(probe.note_rows() == 0);

  flush();
  const int result = suite_test::done("examples-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
