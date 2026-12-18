/* SPDX-License-Identifier: Unlicense */

#include "atari_basic.hpp"
#include "basic.hpp"
#include "check.hpp"
#include "highlight.hpp"
#include "language.hpp"
#include "tokens.hpp"

#include <iostream>
#include <string>

namespace {

std::string unhex(const char* hex)
{
  std::string out;
  for (std::size_t i = 0; hex[i] != '\0'; i += 2) {
    unsigned value = 0;
    if (hex[i] >= '0' && hex[i] <= '9')
      value = static_cast<unsigned>(hex[i] - '0') << 4;
    else
      value = static_cast<unsigned>(hex[i] - 'a' + 10) << 4;
    if (hex[i + 1] >= '0' && hex[i + 1] <= '9')
      value |= static_cast<unsigned>(hex[i + 1] - '0');
    else
      value |= static_cast<unsigned>(hex[i + 1] - 'a' + 10);
    out.push_back(static_cast<char>(value));
  }
  return out;
}

const char kPrint[] = "0000000100010101010101010b01000a000a0a200f02484916";
const char kLet[] =
    "00000001010102010a010a011901d80000800000000000000a000f0f36802d0e41250000000016";
const char kTurbo[] =
    "00000001010102010a010a013001c90000800000000000000a000f0f3e80200e410300000000161400111136802d80"
    "250e"
    "410100000000161e0006063f16";

void expect_list(codeit::TokenKind kind, const char* hex, const char* want, const char* what)
{
  std::string listing = "unchanged";
  CHECK(codeit::detokenize(kind, unhex(hex), listing));
  if (listing != want)
    std::cerr << what << " got [" << listing << "] want [" << want << "]\n";
  CHECK(listing == want);
}

}  // namespace

int main()
{
  CHECK(codeit::language_from_path("hello.abt") == codeit::Language::AtariBasic);
  CHECK(codeit::language_from_path("HELLO.ABT") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("greet.aba") == codeit::Language::AtariBasic);
  CHECK(codeit::language_from_path("hello.tbt") == codeit::Language::TurboBasic);
  CHECK(codeit::language_from_path("HELLO.TBT") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("hello.tbx") == codeit::Language::TurboBasic);
  codeit::TokenKind kind = codeit::TokenKind::Cbm2;
  CHECK(codeit::token_kind("dir/hello.abt", kind));
  CHECK(kind == codeit::TokenKind::Atari);
  CHECK(codeit::token_kind("dir/hello.tbt", kind));
  CHECK(kind == codeit::TokenKind::Turbo);
  CHECK(!codeit::token_kind("dir/HELLO.ABT", kind));
  CHECK(!codeit::token_kind("dir/greet.aba", kind));
  CHECK(!codeit::token_kind("dir/hello.tbx", kind));

  expect_list(codeit::TokenKind::Atari, kPrint, "10 PRINT \"HI\"\n", "print");
  const auto printed = codeit::check_atari_basic("10 PRINT \"HI\"\n");
  CHECK(printed.empty());
  expect_list(codeit::TokenKind::Atari, kLet, "10 X = 25\n", "let");
  const auto let = codeit::check_atari_basic("10 X = 25\n");
  if (!let.empty())
    std::cerr << "let [" << let[0].message << "]\n";
  CHECK(let.empty());

  const char* turbo_list = "10 WHILE I < 3\n20 I = I + 1\n30 WEND\n";
  expect_list(codeit::TokenKind::Turbo, kTurbo, turbo_list, "turbo");
  const auto turbo = codeit::check_basic(turbo_list, codeit::BasicDialect::Turbo);
  if (!turbo.empty())
    std::cerr << "turbo [" << turbo[0].message << "] line " << turbo[0].line << "\n";
  CHECK(turbo.empty());
  const auto atari_while = codeit::check_atari_basic(turbo_list);
  CHECK(!atari_while.empty());
  CHECK(atari_while[0].message == "Unknown keyword.");

  std::string listing = "unchanged";
  CHECK(!codeit::detokenize(codeit::TokenKind::Atari, "10 PRINT \"HI\"\n", listing));
  CHECK(listing == "unchanged");

  const auto styles = codeit::highlight(codeit::Language::TurboBasic, turbo_list);
  const auto at = std::string(turbo_list).find("WHILE");
  CHECK(at != std::string::npos);
  CHECK(styles[at] == codeit::kStyleKeyword);

  return suite_test::done("m72-basic");
}
