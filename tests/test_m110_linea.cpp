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

void expect_clean(const std::string& text, codeit::M68kPin pin, const char* what)
{
  const auto notes = codeit::check_m68000(text, pin);
  for (const auto& note : notes)
    std::cerr << what << " line " << note.line << " [" << note.message << "]\n";
  CHECK(notes.empty());
}

}  // namespace

int main()
{
  const char* range =
      " $A000\n"
      " $A001\n"
      " $A00F\n"
      " $a00f\n"
      " rts\n";
  expect_clean(range, codeit::M68kPin::AtariSt, "st range");
  expect_clean(range, codeit::M68kPin::Macintosh, "mac range");

  const char* past =
      " $A010\n"
      " $AFFF\n"
      " $A000.W d0\n"
      " _Init\n";
  const auto st = codeit::check_m68000(past, codeit::M68kPin::AtariSt);
  CHECK(st.size() == 4);
  for (int line = 1; line <= 4; ++line)
    CHECK(note_at(st, line, "Unknown mnemonic."));

  const auto amiga = codeit::check_m68000(range, codeit::M68kPin::Plain);
  CHECK(amiga.size() == 4);
  for (int line = 1; line <= 4; ++line)
    CHECK(note_at(amiga, line, "Unknown mnemonic."));

  const auto mac_past = codeit::check_m68000(past, codeit::M68kPin::Macintosh);
  CHECK(mac_past.size() == 1);
  CHECK(note_at(mac_past, 3, "Unknown mnemonic."));

  const char* a5 = "Name DS.L 1\n move.l Name,d0\n";
  expect_clean(a5, codeit::M68kPin::AtariSt, "st keeps ds");
  const auto mac_a5 = codeit::check_m68000(a5, codeit::M68kPin::Macintosh);
  CHECK(note_at(mac_a5, 2, "That needs A5."));

  return suite_test::done("m110-linea");
}
