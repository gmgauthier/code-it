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
  const auto styles = codeit::highlight(codeit::Language::Applesoft, text);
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
  CHECK(codeit::language_from_path("hello.aps") == codeit::Language::Applesoft);
  CHECK(codeit::language_from_path("HELLO.APS") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("hello.cb2") == codeit::Language::Cbm2);
  CHECK(std::string(codeit::language_name(codeit::Language::Applesoft)) == "Applesoft");

  const auto bad = codeit::check_basic("10 ZIP\n20 GOTO\n30 FOR I=1 TO 2\n40 GOTO 99\n",
                                       codeit::BasicDialect::Applesoft);
  CHECK(bad.size() == 4);
  CHECK(note_at(bad, 1, "Unknown keyword."));
  CHECK(note_at(bad, 2, "Broken statement."));
  CHECK(note_at(bad, 3, "FOR without NEXT."));
  CHECK(note_at(bad, 4, "No such line."));

  const auto clean = codeit::check_basic(
      "10 FOR I=1 TO 3\n20 PRINT \"HI\"\n30 NEXT I\n40 HOME\n50 COLOR=1\n60 HIMEM: 8192\n70 & 0\n",
      codeit::BasicDialect::Applesoft);
  CHECK(clean.empty());
  const auto go_to = codeit::check_basic("10 GO TO 20\n20 END\n", codeit::BasicDialect::Applesoft);
  CHECK(go_to.empty());
  const auto question = codeit::check_basic("10 ? \"HI\"\n", codeit::BasicDialect::Applesoft);
  CHECK(question.empty());
  const auto let_stmt = codeit::check_basic("10 A=1\n", codeit::BasicDialect::Applesoft);
  CHECK(let_stmt.empty());

  const auto elsed = codeit::check_basic("10 ELSE\n", codeit::BasicDialect::Applesoft);
  CHECK(note_at(elsed, 1, "Unknown keyword."));
  const auto mod = codeit::check_basic("10 MOD\n", codeit::BasicDialect::Applesoft);
  CHECK(note_at(mod, 1, "Unknown keyword."));
  const auto clr = codeit::check_basic("10 CLR\n", codeit::BasicDialect::Applesoft);
  CHECK(note_at(clr, 1, "Unknown keyword."));
  const auto letter = codeit::check_basic("10 W 1\n", codeit::BasicDialect::Applesoft);
  CHECK(note_at(letter, 1, "Unknown keyword."));

  const auto still = codeit::check_basic("10 W 53281,0\n", codeit::BasicDialect::Cbm2);
  CHECK(still.empty());

  std::string line239 = "10 REM ";
  line239.append(239 - line239.size(), 'X');
  CHECK(line239.size() == 239);
  CHECK(codeit::check_basic(line239, codeit::BasicDialect::Applesoft).empty());
  const auto line240 = codeit::check_basic(line239 + "X", codeit::BasicDialect::Applesoft);
  CHECK(line240.size() == 1);
  CHECK(note_at(line240, 1, "That line is too long."));

  const std::string painted = "10 REM hello\n20 COLOR=1\n30 HIMEM: 8192\n40 & 0\n50 ? 1\n";
  expect_style(painted, "REM", codeit::kStyleComment, "remark");
  expect_style(painted, "COLOR=", codeit::kStyleKeyword, "color");
  expect_style(painted, "HIMEM:", codeit::kStyleKeyword, "himem");
  expect_style(painted, "&", codeit::kStyleKeyword, "ampersand");
  expect_style(painted, "?", codeit::kStyleKeyword, "question");
  expect_style(painted, "10", codeit::kStyleNumber, "line number");

  return suite_test::done("m62-basic");
}
