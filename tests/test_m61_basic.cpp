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
  const auto styles = codeit::highlight(codeit::Language::Cbm2, text);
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
  CHECK(codeit::language_from_path("hello.cb2") == codeit::Language::Cbm2);
  CHECK(codeit::language_from_path("HELLO.CB2") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("x.bas") == codeit::Language::Plain);
  CHECK(std::string(codeit::language_name(codeit::Language::Cbm2)) == "Commodore BASIC");

  const auto bad = codeit::check_basic("10 ZIP\n20 GOTO\n30 FOR I=1 TO 2\n40 GOTO 99\n",
                                       codeit::BasicDialect::Cbm2);
  CHECK(bad.size() == 4);
  CHECK(note_at(bad, 1, "Unknown keyword."));
  CHECK(note_at(bad, 2, "Broken statement."));
  CHECK(note_at(bad, 3, "FOR without NEXT."));
  CHECK(note_at(bad, 4, "No such line."));

  const auto clean =
      codeit::check_basic("10 FOR I=1 TO 3\n20 PRINT I\n30 NEXT I\n", codeit::BasicDialect::Cbm2);
  CHECK(clean.empty());
  const auto go_to = codeit::check_basic("10 GO TO 20\n20 END\n", codeit::BasicDialect::Cbm2);
  CHECK(go_to.empty());
  const auto question = codeit::check_basic("10 ? \"HI\"\n", codeit::BasicDialect::Cbm2);
  CHECK(question.empty());
  const auto abbrev = codeit::check_basic("10 W 53281,0\n", codeit::BasicDialect::Cbm2);
  CHECK(abbrev.empty());
  const auto ambiguous = codeit::check_basic("10 P 1\n", codeit::BasicDialect::Cbm2);
  CHECK(note_at(ambiguous, 1, "Unknown keyword."));
  const auto let_stmt = codeit::check_basic("10 A=1\n", codeit::BasicDialect::Cbm2);
  CHECK(let_stmt.empty());
  const auto elsed = codeit::check_basic("10 ELSE\n", codeit::BasicDialect::Cbm2);
  CHECK(note_at(elsed, 1, "Unknown keyword."));

  std::string line80 = "10 REM ";
  line80.append(80 - line80.size(), 'X');
  CHECK(line80.size() == 80);
  CHECK(codeit::check_basic(line80, codeit::BasicDialect::Cbm2).empty());
  const auto line81 = codeit::check_basic(line80 + "X", codeit::BasicDialect::Cbm2);
  CHECK(line81.size() == 1);
  CHECK(note_at(line81, 1, "That line is too long."));

  const std::string painted = "10 REM hello\n20 PRINT \"HI\"\n30 ? 1\n";
  expect_style(painted, "REM", codeit::kStyleComment, "remark");
  expect_style(painted, "PRINT", codeit::kStyleKeyword, "print");
  expect_style(painted, "HI", codeit::kStyleString, "string");
  expect_style(painted, "?", codeit::kStyleKeyword, "question");
  expect_style(painted, "10", codeit::kStyleNumber, "line number");

  return suite_test::done("m61-basic");
}
