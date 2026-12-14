/* SPDX-License-Identifier: Unlicense */

#include "atari_basic.hpp"
#include "check.hpp"
#include "highlight.hpp"
#include "language.hpp"

#include <iostream>
#include <string>
#include <vector>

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
  const auto styles = codeit::highlight(codeit::Language::AtariBasic, text);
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
  CHECK(codeit::language_from_path("x.aba") == codeit::Language::AtariBasic);
  CHECK(codeit::language_from_path("/tmp/dir/LIST.aba") == codeit::Language::AtariBasic);
  CHECK(codeit::language_from_path("x.bas") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("x.lst") == codeit::Language::Plain);
  CHECK(std::string(codeit::language_name(codeit::Language::AtariBasic)) == "Atari BASIC");

  const auto bad = codeit::check_atari_basic("10 ZIP\n20 GOTO\n30 FOR I=1 TO 2\n40 GOTO 99\n");
  CHECK(bad.size() == 4);
  CHECK(note_at(bad, 1, "Unknown keyword."));
  CHECK(note_at(bad, 2, "Broken statement."));
  CHECK(note_at(bad, 3, "FOR without NEXT."));
  CHECK(note_at(bad, 4, "No such line."));

  const auto clean =
      codeit::check_atari_basic("10 FOR I=1 TO 3\n20 PRINT I\n30 NEXT I\n40 G. 10\n");
  CHECK(clean.empty());

  const auto go_to = codeit::check_atari_basic("10 GO TO 20\n20 END\n");
  CHECK(go_to.empty());
  const auto let_stmt = codeit::check_atari_basic("10 A=1\n");
  CHECK(let_stmt.empty());
  const auto on_goto = codeit::check_atari_basic("10 ON A GOTO 20, 30\n20 END\n30 END\n");
  CHECK(on_goto.empty());
  const auto on_gosub = codeit::check_atari_basic("10 ON A gosub 20\n20 RETURN\n");
  CHECK(on_gosub.empty());
  const auto remark = codeit::check_atari_basic("10 REM : ZIP\n");
  CHECK(remark.empty());

  const auto mismatch = codeit::check_atari_basic("10 FOR I=1 TO 2\n20 NEXT J\n");
  CHECK(note_at(mismatch, 2, "Broken statement."));
  CHECK(note_at(mismatch, 1, "FOR without NEXT."));

  const auto bare_goto = codeit::check_atari_basic("10 GOTO\n");
  CHECK(bare_goto.size() == 1);
  CHECK(note_at(bare_goto, 1, "Broken statement."));

  const auto no_then = codeit::check_atari_basic("10 IF 1\n");
  CHECK(note_at(no_then, 1, "Broken statement."));

  std::string rem120 = "10 REM ";
  rem120.append(120 - rem120.size(), 'X');
  CHECK(rem120.size() == 120);
  CHECK(codeit::check_atari_basic(rem120).empty());
  const auto rem121 = codeit::check_atari_basic(rem120 + "X");
  CHECK(rem121.size() == 1);
  CHECK(note_at(rem121, 1, "That line is too long."));

  const std::string painted = "10 REM hello\n20 PRINT \"HI\"\n30 ? 1\n";
  expect_style(painted, "REM", codeit::kStyleComment, "remark");
  expect_style(painted, "PRINT", codeit::kStyleKeyword, "print");
  expect_style(painted, "HI", codeit::kStyleString, "string");
  expect_style(painted, "?", codeit::kStyleKeyword, "question");
  expect_style(painted, "10", codeit::kStyleNumber, "line number");

  return suite_test::done("m21-basic");
}
