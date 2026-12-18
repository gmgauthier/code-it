/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "m68000.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

bool note_at(const std::vector<codeit::M68kNote>& notes, int line, const char* message)
{
  for (const auto& note : notes) {
    if (note.line == line && note.message == message)
      return true;
  }
  return false;
}

void expect_clean(const std::string& text, const char* what)
{
  const auto notes = codeit::check_m68000(text);
  for (const auto& note : notes)
    std::cerr << what << " line " << note.line << " [" << note.message << "]\n";
  CHECK(notes.empty());
  const auto mac = codeit::check_m68000(text, codeit::M68kPin::Macintosh);
  for (const auto& note : mac)
    std::cerr << what << " mac line " << note.line << " [" << note.message << "]\n";
  CHECK(mac.empty());
}

}  // namespace

int main()
{
  expect_clean(" movec d0,vbr\n opt p=68010\n", "opt 68010 above");
  expect_clean(" movec d0,vbr\n machine 68010\n", "machine 68010 above");
  expect_clean(" bra.l next\n opt p=68020\nnext nop\n", "opt 68020 above");
  expect_clean(" bra.l next\n machine 68020\nnext nop\n", "machine 68020 above");
  expect_clean(" movec d0,vbr\n mc68010\n", "mc68010 above");
  expect_clean(" bra.l next\n mc68020\nnext nop\n", "mc68020 above");

  const auto still = codeit::check_m68000(" bra.l next\n opt p=68010\n");
  CHECK(still.size() == 1);
  CHECK(note_at(still, 1, "That needs the 68020."));

  const auto plain = codeit::check_m68000(" movec d0,vbr\n");
  CHECK(note_at(plain, 1, "That needs the 68010."));

  const auto commented = codeit::check_m68000(" ; opt p=68010\n movec d0,vbr\n");
  CHECK(note_at(commented, 2, "That needs the 68010."));
  const auto star = codeit::check_m68000("* opt p=68010\n movec d0,vbr\n");
  CHECK(note_at(star, 2, "That needs the 68010."));

  expect_clean(
      " bra.l next\n"
      " movec d0,vbr\n"
      " opt p=68010\n"
      " opt p=68020\n"
      "next nop\n",
      "highest ask");
  expect_clean(
      " bra.l next\n"
      " opt p=68020\n"
      " opt p=68000\n"
      "next nop\n",
      "lower ask stays up");
  expect_clean(" bra.l next\n opt p=68020,p=68000\nnext nop\n", "one line keeps the high ask");

  const auto hidden = codeit::check_m68000(
      " mac macro\n move.l \\1,d0\n opt p=68010\n endm\n mac a0\n movec d0,vbr\n");
  CHECK(note_at(hidden, 6, "That needs the 68010."));

  return suite_test::done("m100-cpu");
}
