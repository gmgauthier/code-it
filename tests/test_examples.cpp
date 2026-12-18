/* SPDX-License-Identifier: Unlicense */

#include "action.hpp"
#include "assemble.hpp"
#include "atari_basic.hpp"
#include "basic.hpp"
#include "c89.hpp"
#include "carets.hpp"
#include "catalog.hpp"
#include "check.hpp"
#include "debug.hpp"
#include "highlight.hpp"
#include "language.hpp"
#include "m68000.hpp"
#include "minimap.hpp"
#include "mos6502.hpp"
#include "tokens.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {

std::string read_file(const std::filesystem::path& path)
{
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    std::cerr << "missing " << path << "\n";
    CHECK(false);
    return {};
  }
  return std::string(std::istreambuf_iterator<char>(in), {});
}

template <typename Note>
void expect_clean(const std::vector<Note>& notes, const char* what)
{
  for (const auto& note : notes)
    std::cerr << what << " line " << note.line << " [" << note.message << "]\n";
  CHECK(notes.empty());
}

bool note_at(const std::vector<codeit::M68kNote>& notes, int line, const char* message)
{
  for (const auto& note : notes) {
    if (note.line == line && note.message == message)
      return true;
  }
  return false;
}

void expect_lines(const std::vector<codeit::M68kNote>& notes, int first, int last,
                  const char* message, const char* what)
{
  const int count = last - first + 1;
  if (static_cast<int>(notes.size()) != count) {
    std::cerr << what << " notes " << notes.size() << " want " << count << "\n";
    for (const auto& note : notes)
      std::cerr << "  line " << note.line << " [" << note.message << "]\n";
  }
  CHECK(static_cast<int>(notes.size()) == count);
  for (int line = first; line <= last; ++line) {
    if (!note_at(notes, line, message))
      std::cerr << what << " missing line " << line << " [" << message << "]\n";
    CHECK(note_at(notes, line, message));
  }
}

void expect_language(const std::filesystem::path& path, codeit::Language language, const char* name)
{
  CHECK(codeit::language_from_path(path.string()) == language);
  CHECK(std::string(codeit::language_name(language)) == name);
}

void expect_style(const std::string& text, codeit::Language language, const std::string& token,
                  unsigned char want, const char* what)
{
  const auto styles = codeit::highlight(language, text);
  CHECK(styles.size() == text.size());
  const auto at = text.find(token);
  if (at == std::string::npos)
    std::cerr << what << " missing [" << token << "]\n";
  CHECK(at != std::string::npos);
  if (at == std::string::npos)
    return;
  bool ok = true;
  for (std::size_t i = 0; i < token.size(); ++i) {
    if (styles[at + i] != want)
      ok = false;
  }
  if (!ok)
    std::cerr << what << " style " << static_cast<int>(styles[at]) << " want "
              << static_cast<int>(want) << "\n";
  CHECK(ok);
}

}  // namespace

int main(int argc, char** argv)
{
  if (argc < 2)
    return 1;
  const std::filesystem::path root(argv[1]);

  const auto hello = read_file(root / "traditional" / "hello.c");
  expect_language(root / "traditional" / "hello.c", codeit::Language::C89, "C89");
  expect_clean(codeit::check_c89(hello).notes, "hello.c");
  expect_style(hello, codeit::Language::C89, "int", codeit::kStyleKeyword, "hello.c");

  const auto debug_src = read_file(root / "traditional" / "debug.c");
  const auto debug_path = (root / "traditional" / "debug.c").string();
  expect_language(debug_path, codeit::Language::C89, "C89");
  expect_clean(codeit::check_c89(debug_src).notes, "debug.c");
  expect_style(debug_src, codeit::Language::C89, "int", codeit::kStyleKeyword, "debug.c");
  codeit::DebugCommand debug;
  CHECK(codeit::plan_debug(debug_path, debug));
  CHECK(debug.argv == std::vector<std::string>({"gdb", "-batch", "-ex", "quit", debug_path}));
  CHECK(debug.directory == (root / "traditional").string());

  const auto carets = read_file(root / "traditional" / "carets.c");
  expect_language(root / "traditional" / "carets.c", codeit::Language::C89, "C89");
  expect_clean(codeit::check_c89(carets).notes, "carets.c");
  expect_style(carets, codeit::Language::C89, "int", codeit::kStyleKeyword, "carets.c");
  int caret_lines = 1;
  for (char byte : carets) {
    if (byte == '\n')
      ++caret_lines;
  }
  if (!carets.empty() && carets.back() == '\n')
    --caret_lines;
  CHECK(caret_lines > 1);
  CHECK(codeit::extra_caret_line(1, caret_lines) == 2);
  CHECK(codeit::extra_caret_line(caret_lines, caret_lines) == 1);

  const auto minimap = read_file(root / "traditional" / "minimap.c");
  expect_language(root / "traditional" / "minimap.c", codeit::Language::C89, "C89");
  expect_clean(codeit::check_c89(minimap).notes, "minimap.c");
  expect_style(minimap, codeit::Language::C89, "int", codeit::kStyleKeyword, "minimap.c");
  const auto short_bar = codeit::minimap_bar("int a;");
  const auto long_bar = codeit::minimap_bar("int longer_name(void)");
  CHECK(minimap.find("int a;") != std::string::npos);
  CHECK(short_bar.size() < long_bar.size());
  CHECK(codeit::minimap_bar("").empty());

  const auto flags = read_file(root / "sixteen-bit" / "mac-flags.c");
  expect_language(root / "sixteen-bit" / "mac-flags.c", codeit::Language::C89, "C89");
  expect_clean(codeit::check_c89(flags).notes, "mac-flags.c");
  expect_clean(codeit::check_c89(flags, codeit::CModel::Amiga).notes, "mac-flags.c amiga");
  expect_clean(codeit::check_c89(flags, codeit::CModel::Intel8086).notes, "mac-flags.c 8086");
  const auto flagged = codeit::check_c89(flags, codeit::CModel::Macintosh);
  CHECK(flagged.notes.size() == 1);
  CHECK(flagged.notes[0].line == 6);
  CHECK(flagged.notes[0].message == "That uses the high byte of a pointer.");
  expect_style(flags, codeit::Language::C89, "char", codeit::kStyleKeyword, "mac-flags.c");

  const auto gst = read_file(root / "sixteen-bit" / "gst.c");
  expect_language(root / "sixteen-bit" / "gst.c", codeit::Language::C89, "C89");
  const auto gst_st = codeit::check_c89(gst);
  expect_clean(gst_st.notes, "gst.c");
  CHECK(gst_st.structs.size() == 1);
  CHECK(gst_st.structs[0].name == "Pair");
  CHECK(gst_st.structs[0].size.intel8086 == 2);
  CHECK(gst_st.structs[0].size.atari_st == 2);
  CHECK(gst_st.structs[0].size.amiga == 2);
  CHECK(gst_st.structs[0].size.macintosh == 2);
  for (const auto model :
       {codeit::CModel::Intel8086, codeit::CModel::Amiga, codeit::CModel::Macintosh}) {
    const auto ignored = codeit::check_c89(gst, model);
    CHECK(ignored.notes.size() == 1);
    CHECK(ignored.notes[0].line == 4);
    CHECK(ignored.notes[0].message == "That struct's size differs.");
    CHECK(ignored.structs.size() == 1);
    CHECK(ignored.structs[0].size.atari_st == 4);
  }
  expect_style(gst, codeit::Language::C89, "char", codeit::kStyleKeyword, "gst.c");

  const auto make = read_file(root / "traditional" / "Makefile");
  expect_language(root / "traditional" / "Makefile", codeit::Language::Make, "Make");
  expect_style(make, codeit::Language::Make, "hello", codeit::kStyleHeading, "Makefile");

  const auto greet = read_file(root / "eight-bit" / "greet.aba");
  expect_language(root / "eight-bit" / "greet.aba", codeit::Language::AtariBasic, "Atari BASIC");
  expect_clean(codeit::check_atari_basic(greet), "greet.aba");
  expect_style(greet, codeit::Language::AtariBasic, "PRINT", codeit::kStyleKeyword, "greet.aba");

  const auto vblank = read_file(root / "eight-bit" / "vblank.s65");
  expect_language(root / "eight-bit" / "vblank.s65", codeit::Language::Mos6502, "6502");
  expect_clean(codeit::check_mos6502(vblank), "vblank.s65");
  expect_style(vblank, codeit::Language::Mos6502, "lda", codeit::kStyleKeyword, "vblank.s65");

  const auto directives = read_file(root / "eight-bit" / "directives.m65");
  expect_language(root / "eight-bit" / "directives.m65", codeit::Language::Mos6502, "6502");
  expect_clean(codeit::check_mos6502(directives), "directives.m65");
  expect_style(directives, codeit::Language::Mos6502, "LDA", codeit::kStyleKeyword,
               "directives.m65");

  const auto cbm = read_file(root / "eight-bit" / "hello.cb2");
  expect_language(root / "eight-bit" / "hello.cb2", codeit::Language::Cbm2, "Commodore BASIC");
  expect_clean(codeit::check_basic(cbm, codeit::BasicDialect::Cbm2), "hello.cb2");
  expect_style(cbm, codeit::Language::Cbm2, "PRINT", codeit::kStyleKeyword, "hello.cb2");

  const auto prg = read_file(root / "eight-bit" / "hello.prg");
  expect_language(root / "eight-bit" / "hello.prg", codeit::Language::Cbm2, "Commodore BASIC");
  codeit::TokenKind prg_kind = codeit::TokenKind::Cbm2;
  CHECK(codeit::token_kind((root / "eight-bit" / "hello.prg").string(), prg_kind));
  std::string prg_list;
  CHECK(codeit::detokenize(prg_kind, prg, prg_list));
  expect_clean(codeit::check_basic(prg_list, codeit::BasicDialect::Cbm2), "hello.prg");
  expect_style(prg_list, codeit::Language::Cbm2, "PRINT", codeit::kStyleKeyword, "hello.prg");

  const auto aps = read_file(root / "eight-bit" / "hello.aps");
  expect_language(root / "eight-bit" / "hello.aps", codeit::Language::Applesoft, "Applesoft");
  expect_clean(codeit::check_basic(aps, codeit::BasicDialect::Applesoft), "hello.aps");
  expect_style(aps, codeit::Language::Applesoft, "PRINT", codeit::kStyleKeyword, "hello.aps");

  const auto apt = read_file(root / "eight-bit" / "hello.apt");
  expect_language(root / "eight-bit" / "hello.apt", codeit::Language::Applesoft, "Applesoft");
  codeit::TokenKind apt_kind = codeit::TokenKind::Cbm2;
  CHECK(codeit::token_kind((root / "eight-bit" / "hello.apt").string(), apt_kind));
  CHECK(apt_kind == codeit::TokenKind::Applesoft);
  std::string apt_list;
  CHECK(codeit::detokenize(apt_kind, apt, apt_list));
  expect_clean(codeit::check_basic(apt_list, codeit::BasicDialect::Applesoft), "hello.apt");
  expect_style(apt_list, codeit::Language::Applesoft, "COLOR=", codeit::kStyleKeyword, "hello.apt");

  const auto tbx = read_file(root / "eight-bit" / "hello.tbx");
  expect_language(root / "eight-bit" / "hello.tbx", codeit::Language::TurboBasic, "Turbo-BASIC XL");
  expect_clean(codeit::check_basic(tbx, codeit::BasicDialect::Turbo), "hello.tbx");
  expect_style(tbx, codeit::Language::TurboBasic, "WHILE", codeit::kStyleKeyword, "hello.tbx");

  const auto abt = read_file(root / "eight-bit" / "hello.abt");
  expect_language(root / "eight-bit" / "hello.abt", codeit::Language::AtariBasic, "Atari BASIC");
  codeit::TokenKind abt_kind = codeit::TokenKind::Cbm2;
  CHECK(codeit::token_kind((root / "eight-bit" / "hello.abt").string(), abt_kind));
  std::string abt_list;
  CHECK(codeit::detokenize(abt_kind, abt, abt_list));
  expect_clean(codeit::check_atari_basic(abt_list), "hello.abt");
  expect_style(abt_list, codeit::Language::AtariBasic, "PRINT", codeit::kStyleKeyword, "hello.abt");

  const auto tbt = read_file(root / "eight-bit" / "hello.tbt");
  expect_language(root / "eight-bit" / "hello.tbt", codeit::Language::TurboBasic, "Turbo-BASIC XL");
  codeit::TokenKind tbt_kind = codeit::TokenKind::Cbm2;
  CHECK(codeit::token_kind((root / "eight-bit" / "hello.tbt").string(), tbt_kind));
  CHECK(tbt_kind == codeit::TokenKind::Turbo);
  std::string tbt_list;
  CHECK(codeit::detokenize(tbt_kind, tbt, tbt_list));
  expect_clean(codeit::check_basic(tbt_list, codeit::BasicDialect::Turbo), "hello.tbt");
  expect_style(tbt_list, codeit::Language::TurboBasic, "WHILE", codeit::kStyleKeyword, "hello.tbt");

  const auto cb35 = read_file(root / "eight-bit" / "hello.cb35");
  expect_language(root / "eight-bit" / "hello.cb35", codeit::Language::Cbm35, "BASIC 3.5");
  expect_clean(codeit::check_basic(cb35, codeit::BasicDialect::Cbm35), "hello.cb35");
  expect_style(cb35, codeit::Language::Cbm35, "ELSE", codeit::kStyleKeyword, "hello.cb35");

  const auto cb7 = read_file(root / "eight-bit" / "hello.cb7");
  expect_language(root / "eight-bit" / "hello.cb7", codeit::Language::Cbm7, "BASIC 7.0");
  expect_clean(codeit::check_basic(cb7, codeit::BasicDialect::Cbm7), "hello.cb7");
  expect_style(cb7, codeit::Language::Cbm7, "SPRITE", codeit::kStyleKeyword, "hello.cb7");

  const auto dow = read_file(root / "eight-bit" / "dow.act");
  expect_language(root / "eight-bit" / "dow.act", codeit::Language::Action, "Action!");
  expect_clean(codeit::check_action(dow), "dow.act");
  expect_style(dow, codeit::Language::Action, "PROC", codeit::kStyleKeyword, "dow.act");

  const auto hello_act = read_file(root / "eight-bit" / "hello.act");
  const auto hello_act_path = (root / "eight-bit" / "hello.act").string();
  expect_language(hello_act_path, codeit::Language::Action, "Action!");
  expect_clean(codeit::check_action(hello_act), "hello.act");
  expect_style(hello_act, codeit::Language::Action, "PROC", codeit::kStyleKeyword, "hello.act");
  codeit::AssembleCommand effectus;
  CHECK(codeit::plan_assemble(codeit::AssembleFormat::Effectus, hello_act_path, effectus));
  CHECK(effectus.argv.size() == 4);
  CHECK(effectus.argv[0] == "effectus");
  CHECK(effectus.argv[1] == hello_act_path);
  CHECK(effectus.argv[2] == "-o:xex");
  CHECK(effectus.argv[3] == "-target:a8");
  CHECK(effectus.output == (root / "eight-bit" / "hello.xex").string());

  const auto cpu = read_file(root / "sixteen-bit" / "cpu.s68");
  expect_language(root / "sixteen-bit" / "cpu.s68", codeit::Language::M68000, "68000");
  expect_clean(codeit::check_m68000(cpu), "cpu.s68");
  expect_clean(codeit::check_m68000(cpu, codeit::M68kPin::Macintosh), "cpu.s68 mac");
  expect_style(cpu, codeit::Language::M68000, "movec", codeit::kStyleKeyword, "cpu.s68");

  const auto linea = read_file(root / "sixteen-bit" / "linea.s68");
  expect_language(root / "sixteen-bit" / "linea.s68", codeit::Language::M68000, "68000");
  expect_clean(codeit::check_m68000(linea, codeit::M68kPin::AtariSt), "linea.s68");
  expect_clean(codeit::check_m68000(linea, codeit::M68kPin::Macintosh), "linea.s68 mac");
  expect_lines(codeit::check_m68000(linea), 2, 3, "Unknown mnemonic.", "linea.s68 plain");
  expect_style(linea, codeit::Language::M68000, "rts", codeit::kStyleKeyword, "linea.s68");

  const auto tos = read_file(root / "sixteen-bit" / "hello.s68");
  expect_language(root / "sixteen-bit" / "hello.s68", codeit::Language::M68000, "68000");
  expect_clean(codeit::check_m68000(tos), "hello.s68");
  expect_style(tos, codeit::Language::M68000, "move.l", codeit::kStyleKeyword, "hello.s68");

  const auto mac = read_file(root / "sixteen-bit" / "mac.s68");
  expect_language(root / "sixteen-bit" / "mac.s68", codeit::Language::M68000, "68000");
  expect_clean(codeit::check_m68000(mac, codeit::M68kPin::Macintosh), "mac.s68");
  expect_lines(codeit::check_m68000(mac), 4, 11, "Unknown mnemonic.", "mac.s68 plain");
  expect_lines(codeit::check_m68000(mac, codeit::M68kPin::AtariSt), 5, 11, "Unknown mnemonic.",
               "mac.s68 st");
  expect_style(mac, codeit::Language::M68000, "move.l", codeit::kStyleKeyword, "mac.s68");

  const auto traps = read_file(root / "sixteen-bit" / "mac-traps.s68");
  expect_language(root / "sixteen-bit" / "mac-traps.s68", codeit::Language::M68000, "68000");
  expect_lines(codeit::check_m68000(traps, codeit::M68kPin::Macintosh), 3, 9, "Unknown mnemonic.",
               "mac-traps.s68");
  expect_lines(codeit::check_m68000(traps), 3, 9, "Unknown mnemonic.", "mac-traps.s68 plain");
  expect_lines(codeit::check_m68000(traps, codeit::M68kPin::AtariSt), 3, 9, "Unknown mnemonic.",
               "mac-traps.s68 st");

  const auto a5 = read_file(root / "sixteen-bit" / "mac-a5.s68");
  expect_language(root / "sixteen-bit" / "mac-a5.s68", codeit::Language::M68000, "68000");
  expect_lines(codeit::check_m68000(a5, codeit::M68kPin::Macintosh), 3, 9, "That needs A5.",
               "mac-a5.s68");
  expect_clean(codeit::check_m68000(a5), "mac-a5.s68 plain");

  const auto app = read_file(root / "sixteen-bit" / "mac-app.s68");
  expect_language(root / "sixteen-bit" / "mac-app.s68", codeit::Language::M68000, "68000");
  expect_clean(codeit::check_m68000(app, codeit::M68kPin::Macintosh), "mac-app.s68");
  expect_lines(codeit::check_m68000(app), 5, 5, "Unknown mnemonic.", "mac-app.s68 plain");

  const auto macro = read_file(root / "sixteen-bit" / "mac-macro.s68");
  expect_language(root / "sixteen-bit" / "mac-macro.s68", codeit::Language::M68000, "68000");
  expect_lines(codeit::check_m68000(macro, codeit::M68kPin::Macintosh), 2, 2, "Unchecked.",
               "mac-macro.s68");
  expect_lines(codeit::check_m68000(macro), 2, 2, "Unchecked.", "mac-macro.s68 plain");

  const auto rmaker = read_file(root / "sixteen-bit" / "demo.r");
  expect_language(root / "sixteen-bit" / "demo.r", codeit::Language::RMaker, "RMaker");
  CHECK(codeit::language_from_path("Demo.R") == codeit::Language::Plain);
  expect_style(rmaker, codeit::Language::RMaker, "* Macintosh", codeit::kStyleComment, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "indented star", codeit::kStyleComment, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "Demo.rsrc", codeit::kStyleHeading, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "Type", codeit::kStyleKeyword, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "MENU", codeit::kStyleKeyword, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "STR#", codeit::kStyleKeyword, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "GNRL", codeit::kStyleKeyword, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, ".H", codeit::kStylePreprocessor, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, ".P", codeit::kStylePreprocessor, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, ".S", codeit::kStylePreprocessor, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, ".L", codeit::kStylePreprocessor, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, ".W", codeit::kStylePreprocessor, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, ".B", codeit::kStylePreprocessor, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, ".I", codeit::kStylePreprocessor, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, ".C", codeit::kStylePreprocessor, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "5880", codeit::kStyleNumber, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "Code-It", codeit::kStyleString, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "C string", codeit::kStyleString, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "80000", codeit::kStyleNumber, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "$80", codeit::kStyleNumber, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "-1", codeit::kStyleNumber, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "32", codeit::kStyleNumber, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "About", codeit::kStyleDefault, "demo.r");
  expect_style(rmaker, codeit::Language::RMaker, "Hello", codeit::kStyleDefault, "demo.r");

  const auto demo_bin = read_file(root / "sixteen-bit" / "demo.bin");
  const auto demo_path = root / "sixteen-bit" / "demo.bin";
  CHECK(codeit::language_from_path(demo_path.string()) == codeit::Language::Plain);
  const auto demo_catalog = codeit::read_catalog(demo_path.string(), demo_bin);
  CHECK(demo_catalog.kind == codeit::CatalogKind::MacBinary);
  CHECK(demo_catalog.entries.size() == 4);
  CHECK(demo_catalog.entries[0].name == "CODE 0 Start");
  CHECK(demo_catalog.entries[1].name == "CODE 1 More");
  CHECK(demo_catalog.entries[2].name == "MENU -1");
  CHECK(demo_catalog.entries[3].name == "STR 128 Hello");
  CHECK(codeit::catalog_status(demo_catalog) == "4 resources.");

  const auto dos = read_file(root / "eight-bit" / "dos.atr");
  const auto dos_list = codeit::read_catalog((root / "eight-bit" / "dos.atr").string(), dos);
  CHECK(dos_list.kind == codeit::CatalogKind::Atr);
  CHECK(dos_list.entries.size() == 2);
  CHECK(dos_list.entries[0].name == "HELLO.BAS");
  CHECK(dos_list.entries[1].name == "NOTES.TXT");
  CHECK(codeit::read_catalog((root / "eight-bit" / "DOS.ATR").string(), dos).kind ==
        codeit::CatalogKind::Atr);

  const auto disk = read_file(root / "eight-bit" / "disk.d64");
  const auto disk_list = codeit::read_catalog((root / "eight-bit" / "disk.d64").string(), disk);
  CHECK(disk_list.kind == codeit::CatalogKind::D64);
  CHECK(disk_list.entries.size() == 2);
  CHECK(disk_list.entries[0].name == "HELLO");
  CHECK(disk_list.entries[1].name == "notes");

  const auto apple = read_file(root / "eight-bit" / "catalog.dsk");
  const auto apple_list =
      codeit::read_catalog((root / "eight-bit" / "catalog.dsk").string(), apple);
  CHECK(apple_list.kind == codeit::CatalogKind::Dsk);
  CHECK(apple_list.entries.size() == 2);
  CHECK(apple_list.entries[0].name == "HELLO");
  CHECK(apple_list.entries[1].name == "STARTUP");

  return suite_test::done("examples");
}
