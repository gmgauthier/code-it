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
  if (!notes.empty())
    std::cerr << what << " line " << notes[0].line << " [" << notes[0].message << "]\n";
  CHECK(notes.empty());
}

void expect_unknown(const std::string& text, codeit::M68kPin pin, int line, const char* what)
{
  const auto notes = codeit::check_m68000(text, pin);
  if (!note_at(notes, line, "Unknown mnemonic.")) {
    std::cerr << what << " missing unknown on " << line << "\n";
    for (const auto& note : notes)
      std::cerr << "  line " << note.line << " [" << note.message << "]\n";
  }
  CHECK(note_at(notes, line, "Unknown mnemonic."));
}

}  // namespace

int main()
{
  const char* traps =
      "$A000\n"
      "$AFFF\n"
      "$A9BD\n"
      "$a9bd\n"
      "_GetNewWindow\n"
      "_getnewwindow\n";
  expect_clean(traps, codeit::M68kPin::Macintosh, "mac traps");

  const char* not_traps =
      "$9FFF d0\n"
      "$B000 d0\n"
      "$A00 d0\n"
      "$A0000 d0\n"
      "GetNewWindow d0\n";
  const auto mac_miss = codeit::check_m68000(not_traps, codeit::M68kPin::Macintosh);
  CHECK(mac_miss.size() == 5);
  for (int line = 1; line <= 5; ++line)
    expect_unknown(not_traps, codeit::M68kPin::Macintosh, line, "not a trap");

  const char* a_line =
      "$A9BD\n"
      "_GetNewWindow\n";
  const auto plain = codeit::check_m68000(a_line);
  CHECK(plain.size() == 2);
  CHECK(note_at(plain, 1, "Unknown mnemonic."));
  CHECK(note_at(plain, 2, "Unknown mnemonic."));
  const auto explicit_plain = codeit::check_m68000(a_line, codeit::M68kPin::Plain);
  CHECK(explicit_plain.size() == 2);
  CHECK(note_at(explicit_plain, 1, "Unknown mnemonic."));
  CHECK(note_at(explicit_plain, 2, "Unknown mnemonic."));

  const char* a5_ok =
      "        MOVE.L ThePort(A5),A0\n"
      "        MOVE.L ThePort(A5,D0.W),D0\n"
      "        LEA    ThePort(A5),A0\n"
      "ThePort DS.L 1\n";
  expect_clean(a5_ok, codeit::M68kPin::Macintosh, "a5 disp");

  const char* a5_bare =
      "        MOVE.L ThePort,A0\n"
      "ThePort DS.L 1\n";
  const auto bare = codeit::check_m68000(a5_bare, codeit::M68kPin::Macintosh);
  CHECK(bare.size() == 1);
  CHECK(note_at(bare, 1, "That needs A5."));
  expect_clean(a5_bare, codeit::M68kPin::Plain, "plain ds");

  const char* a5_forms =
      "        MOVE.L #ThePort,D0\n"
      "        MOVE.L ThePort(A0),D0\n"
      "        MOVE.L ThePort(PC),D0\n"
      "        MOVE.L ThePort,ThePort\n"
      "ThePort: DS.L 1\n";
  const auto forms = codeit::check_m68000(a5_forms, codeit::M68kPin::Macintosh);
  CHECK(forms.size() == 4);
  CHECK(note_at(forms, 1, "That needs A5."));
  CHECK(note_at(forms, 2, "That needs A5."));
  CHECK(note_at(forms, 3, "That needs A5."));
  CHECK(note_at(forms, 4, "That needs A5."));

  const char* in_macro =
      "        MACRO\n"
      "ThePort DS.L 1\n"
      "        ENDM\n"
      "        MOVE.L ThePort,A0\n";
  const auto macro_notes = codeit::check_m68000(in_macro, codeit::M68kPin::Macintosh);
  CHECK(macro_notes.size() == 1);
  CHECK(note_at(macro_notes, 1, "Unchecked."));

  return suite_test::done("m50-mac");
}
