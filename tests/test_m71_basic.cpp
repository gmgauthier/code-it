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
    "\x0D\x08\x0A\x00\xB2\x20"
    "APPLE\x00"
    "\x18\x08\x14\x00\xBA\x20\"HI\"\x00"
    "\x1F\x08\x1E\x00\xA0\x31\x00"
    "\x00\x00";

const char kListing[] = "10 REM APPLE\n20 PRINT \"HI\"\n30 COLOR=1\n";

void expect_list(const std::string& bytes, const char* want, const char* what)
{
  std::string listing = "unchanged";
  CHECK(codeit::detokenize(codeit::TokenKind::Applesoft, bytes, listing));
  if (listing != want)
    std::cerr << what << " got [" << listing << "] want [" << want << "]\n";
  CHECK(listing == want);
}

void expect_reject(const std::string& bytes, const char* what)
{
  std::string listing = "unchanged";
  CHECK(!codeit::detokenize(codeit::TokenKind::Applesoft, bytes, listing));
  CHECK(listing == "unchanged");
  if (listing != "unchanged")
    std::cerr << what << " wrote a listing\n";
}

}  // namespace

int main()
{
  CHECK(codeit::language_from_path("hello.apt") == codeit::Language::Applesoft);
  CHECK(codeit::language_from_path("HELLO.APT") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("hello.aps") == codeit::Language::Applesoft);
  codeit::TokenKind kind = codeit::TokenKind::Cbm2;
  CHECK(codeit::token_kind("dir/hello.apt", kind));
  CHECK(kind == codeit::TokenKind::Applesoft);
  CHECK(!codeit::token_kind("dir/HELLO.APT", kind));
  CHECK(!codeit::token_kind("dir/hello.aps", kind));
  CHECK(codeit::token_kind("dir/hello.prg", kind));
  CHECK(kind == codeit::TokenKind::Cbm2);

  const std::string hello(kHello, sizeof(kHello) - 1);
  expect_list(hello, kListing, "image");
  const auto notes = codeit::check_basic(kListing, codeit::BasicDialect::Applesoft);
  if (!notes.empty())
    std::cerr << "note [" << notes[0].message << "]\n";
  CHECK(notes.empty());

  std::string prefixed;
  prefixed.push_back(static_cast<char>(hello.size() & 0xFF));
  prefixed.push_back(static_cast<char>((hello.size() >> 8) & 0xFF));
  prefixed += hello;
  expect_list(prefixed, kListing, "length");

  expect_list(std::string("\x09\x08\x0A\x00\xB2\x20\xC1\x00\x00\x00", 10), "10 REM A\n", "high");
  expect_list(std::string("\x09\x08\x0A\x00"
                          "MOD\x00\x00\x00",
                          10),
              "10 MOD\n", "mod");
  const auto integer = codeit::check_basic("10 MOD\n", codeit::BasicDialect::Applesoft);
  CHECK(integer.size() == 1);
  CHECK(integer[0].message == "Unknown keyword.");

  expect_list(std::string("\x00\x00", 2), "", "empty");
  expect_reject("10 PRINT \"HI\"\n", "text");
  std::string shifted = hello;
  shifted[0] = static_cast<char>(0x0E);
  expect_reject(shifted, "pointer");

  const auto styles = codeit::highlight(codeit::Language::Applesoft, kListing);
  const auto at = std::string(kListing).find("COLOR=");
  CHECK(at != std::string::npos);
  CHECK(styles[at] == codeit::kStyleKeyword);
  CHECK(styles[at + 5] == codeit::kStyleKeyword);

  return suite_test::done("m71-basic");
}
