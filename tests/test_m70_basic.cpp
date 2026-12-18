/* SPDX-License-Identifier: Unlicense */

#include "basic.hpp"
#include "check.hpp"
#include "highlight.hpp"
#include "language.hpp"
#include "tokens.hpp"

#include <iostream>
#include <string>

namespace {

const char kHello[] =
    "\x01\x08"
    "\x0D\x08\x0A\x00\x8F\x20HELLO\x00"
    "\x18\x08\x14\x00\x99\x20\"HI\"\x00"
    "\x00\x00";

const char kGoto[] =
    "\x01\x08"
    "\x0C\x08\x0A\x00\xCB\x20\xA4\x20\x32\x30\x00"
    "\x12\x08\x14\x00\x80\x00"
    "\x00\x00";

const char kPetscii[] =
    "\x01\x08"
    "\x0B\x08\x0A\x00\x99\x20\"\xC1\"\x00"
    "\x00\x00";

void expect_list(const std::string& bytes, const char* want, const char* what)
{
  std::string listing = "unchanged";
  CHECK(codeit::detokenize(codeit::TokenKind::Cbm2, bytes, listing));
  if (listing != want)
    std::cerr << what << " got [" << listing << "] want [" << want << "]\n";
  CHECK(listing == want);
}

void expect_reject(const std::string& bytes, const char* what)
{
  std::string listing = "unchanged";
  CHECK(!codeit::detokenize(codeit::TokenKind::Cbm2, bytes, listing));
  if (listing != "unchanged")
    std::cerr << what << " wrote [" << listing << "]\n";
  CHECK(listing == "unchanged");
}

}  // namespace

int main()
{
  CHECK(codeit::language_from_path("hello.prg") == codeit::Language::Cbm2);
  CHECK(std::string(codeit::language_name(codeit::Language::Cbm2)) == "Commodore BASIC");
  CHECK(codeit::language_from_path("HELLO.PRG") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("hello.cb2") == codeit::Language::Cbm2);
  codeit::TokenKind kind = codeit::TokenKind::Cbm2;
  CHECK(codeit::token_kind("dir/hello.prg", kind));
  CHECK(kind == codeit::TokenKind::Cbm2);
  CHECK(!codeit::token_kind("dir/HELLO.PRG", kind));
  CHECK(!codeit::token_kind("dir/hello.cb2", kind));

  const std::string hello(kHello, sizeof(kHello) - 1);
  expect_list(hello, "10 REM HELLO\n20 PRINT \"HI\"\n", "hello");

  const auto notes =
      codeit::check_basic("10 REM HELLO\n20 PRINT \"HI\"\n", codeit::BasicDialect::Cbm2);
  CHECK(notes.empty());

  expect_list(std::string(kGoto, sizeof(kGoto) - 1), "10 GO TO 20\n20 END\n", "goto");
  const auto jump = codeit::check_basic("10 GO TO 20\n20 END\n", codeit::BasicDialect::Cbm2);
  if (!jump.empty())
    std::cerr << "goto note [" << jump[0].message << "]\n";
  CHECK(jump.empty());

  expect_list(std::string(kPetscii, sizeof(kPetscii) - 1), "10 PRINT \"A\"\n", "petscii");

  expect_list(std::string("\x01\x08\x00\x00", 4), "", "empty");
  expect_reject("10 PRINT \"HI\"\n", "text");
  expect_reject(std::string("\x01\x08\x0D\x08", 4), "short");
  std::string shifted = hello;
  shifted[2] = static_cast<char>(0x0E);
  expect_reject(shifted, "pointer");

  const auto styles = codeit::highlight(codeit::Language::Cbm2, "10 REM HELLO\n20 PRINT \"HI\"\n");
  const auto at = std::string("10 REM HELLO\n20 PRINT \"HI\"\n").find("PRINT");
  CHECK(at != std::string::npos);
  CHECK(styles[at] == codeit::kStyleKeyword);

  return suite_test::done("m70-basic");
}
