/* SPDX-License-Identifier: Unlicense */

#include "atari_basic.hpp"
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
  const auto styles = codeit::highlight(codeit::Language::TurboBasic, text);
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
  CHECK(codeit::language_from_path("hello.tbx") == codeit::Language::TurboBasic);
  CHECK(codeit::language_from_path("HELLO.TBX") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("greet.aba") == codeit::Language::AtariBasic);
  CHECK(std::string(codeit::language_name(codeit::Language::TurboBasic)) == "Turbo-BASIC XL");

  const auto clean = codeit::check_basic(
      "10 FOR I=1 TO 3\n20 PR. I\n30 NEXT I\n40 WHILE I<3\n50 I=I+1\n60 WEND\n"
      "70 DO\n80 LOOP\n90 REPEAT\n100 UNTIL 1\n110 PROC DRAW\n120 ENDPROC\n"
      "130 IF A THEN 140\n140 ELSE\n150 ENDIF\n160 . remark\n170 G. 10\n",
      codeit::BasicDialect::Turbo);
  CHECK(clean.empty());

  const auto open_while = codeit::check_basic("10 WHILE 1\n", codeit::BasicDialect::Turbo);
  CHECK(note_at(open_while, 1, "Broken statement."));
  const auto bare_wend = codeit::check_basic("10 WEND\n", codeit::BasicDialect::Turbo);
  CHECK(note_at(bare_wend, 1, "Broken statement."));
  const auto dos = codeit::check_basic("10 DO.\n", codeit::BasicDialect::Turbo);
  CHECK(dos.empty());
  const auto point = codeit::check_basic("10 P. 1,1\n", codeit::BasicDialect::Turbo);
  CHECK(point.empty());
  const auto bare = codeit::check_basic("10 P 1\n", codeit::BasicDialect::Turbo);
  CHECK(note_at(bare, 1, "Unknown keyword."));

  const auto atari_else = codeit::check_atari_basic("10 ELSE\n");
  CHECK(note_at(atari_else, 1, "Unknown keyword."));
  const auto cbm_period = codeit::check_basic("10 PR.\n", codeit::BasicDialect::Cbm2);
  CHECK(note_at(cbm_period, 1, "Unknown keyword."));
  const auto aps_dot = codeit::check_basic("10 . hi\n", codeit::BasicDialect::Applesoft);
  CHECK(note_at(aps_dot, 1, "Broken statement."));

  std::string line120 = "10 REM ";
  line120.append(120 - line120.size(), 'X');
  CHECK(line120.size() == 120);
  CHECK(codeit::check_basic(line120, codeit::BasicDialect::Turbo).empty());
  const auto line121 = codeit::check_basic(line120 + "X", codeit::BasicDialect::Turbo);
  CHECK(line121.size() == 1);
  CHECK(note_at(line121, 1, "That line is too long."));

  const std::string painted = "10 REM hello\n20 PR. 1\n30 . remark\n40 WHILE 1\n";
  expect_style(painted, "REM", codeit::kStyleComment, "remark");
  expect_style(painted, "PR.", codeit::kStyleKeyword, "abbrev");
  expect_style(painted, ". remark", codeit::kStyleComment, "dot");
  expect_style(painted, "WHILE", codeit::kStyleKeyword, "while");

  return suite_test::done("m63-basic");
}
