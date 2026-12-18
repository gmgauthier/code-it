/* SPDX-License-Identifier: Unlicense */

#include "basic.hpp"
#include "check.hpp"
#include "highlight.hpp"
#include "language.hpp"

#include <iostream>
#include <string>

namespace {

bool note_at(const std::vector<codeit::BasicNote>& notes, int line, const char* message)
{
  for (const auto& note : notes) {
    if (note.line == line && note.message == message)
      return true;
  }
  return false;
}

void expect_style(const std::string& text, const std::string& token, unsigned char want,
                  const char* what)
{
  const auto styles = codeit::highlight(codeit::Language::Cbm7, text);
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

int main()
{
  CHECK(codeit::language_from_path("hello.cb7") == codeit::Language::Cbm7);
  CHECK(codeit::language_from_path("HELLO.CB7") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("hello.cb35") == codeit::Language::Cbm35);
  CHECK(std::string(codeit::language_name(codeit::Language::Cbm7)) == "BASIC 7.0");

  const auto clean = codeit::check_basic(
      "10 DO\n20 SPRITE 1,1,1,1,1,1,1,1\n30 SLEEP 1\n40 LOOP\n50 ELSE\n60 WINDOW 1\n",
      codeit::BasicDialect::Cbm7);
  CHECK(clean.empty());

  const auto sprite = codeit::check_basic("10 SPRITE 1,1,1\n", codeit::BasicDialect::Cbm35);
  CHECK(note_at(sprite, 1, "Unknown keyword."));
  const auto sleep = codeit::check_basic("10 SLEEP 1\n", codeit::BasicDialect::Cbm35);
  CHECK(note_at(sleep, 1, "Unknown keyword."));
  const auto letter = codeit::check_basic("10 W 53281,0\n", codeit::BasicDialect::Cbm7);
  CHECK(note_at(letter, 1, "Unknown keyword."));
  const auto wait = codeit::check_basic("10 W 53281,0\n", codeit::BasicDialect::Cbm35);
  CHECK(wait.empty());
  const auto still = codeit::check_basic("10 ELSE\n", codeit::BasicDialect::Cbm2);
  CHECK(note_at(still, 1, "Unknown keyword."));

  std::string line80 = "10 REM ";
  line80.append(80 - line80.size(), 'X');
  CHECK(line80.size() == 80);
  CHECK(codeit::check_basic(line80, codeit::BasicDialect::Cbm7).empty());
  const auto line81 = codeit::check_basic(line80 + "X", codeit::BasicDialect::Cbm7);
  CHECK(note_at(line81, 1, "That line is too long."));

  const std::string painted = "10 REM hello\n20 SPRITE 1\n30 SLEEP 1\n";
  expect_style(painted, "REM", codeit::kStyleComment, "remark");
  expect_style(painted, "SPRITE", codeit::kStyleKeyword, "sprite");
  expect_style(painted, "SLEEP", codeit::kStyleKeyword, "sleep");

  return suite_test::done("m65-basic");
}
