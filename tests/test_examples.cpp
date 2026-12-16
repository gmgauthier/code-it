/* SPDX-License-Identifier: Unlicense */

#include "action.hpp"
#include "atari_basic.hpp"
#include "c89.hpp"
#include "check.hpp"
#include "highlight.hpp"
#include "language.hpp"
#include "m68000.hpp"
#include "mos6502.hpp"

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

  const auto dow = read_file(root / "eight-bit" / "dow.act");
  expect_language(root / "eight-bit" / "dow.act", codeit::Language::Action, "Action!");
  expect_clean(codeit::check_action(dow), "dow.act");
  expect_style(dow, codeit::Language::Action, "PROC", codeit::kStyleKeyword, "dow.act");

  const auto tos = read_file(root / "sixteen-bit" / "hello.s68");
  expect_language(root / "sixteen-bit" / "hello.s68", codeit::Language::M68000, "68000");
  expect_clean(codeit::check_m68000(tos), "hello.s68");
  expect_style(tos, codeit::Language::M68000, "move.l", codeit::kStyleKeyword, "hello.s68");

  return suite_test::done("examples");
}
