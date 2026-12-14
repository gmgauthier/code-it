/* SPDX-License-Identifier: Unlicense */

#include "action.hpp"
#include "check.hpp"
#include "highlight.hpp"
#include "language.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

bool note_at(const std::vector<codeit::ActionNote>& notes, int line, const char* message)
{
  for (const auto& note : notes) {
    if (note.line == line && note.message == message)
      return true;
  }
  return false;
}

bool has_message(const std::vector<codeit::ActionNote>& notes, const char* message)
{
  for (const auto& note : notes) {
    if (note.message == message)
      return true;
  }
  return false;
}

void expect_clean(const std::string& text, const char* what)
{
  const auto notes = codeit::check_action(text);
  if (!notes.empty()) {
    std::cerr << what << " line " << notes[0].line << " [" << notes[0].message << "]\n";
  }
  CHECK(notes.empty());
}

void expect_note(const std::string& text, int line, const char* message, const char* what)
{
  const auto notes = codeit::check_action(text);
  if (!note_at(notes, line, message)) {
    std::cerr << what << " missing line " << line << " [" << message << "]\n";
    for (const auto& note : notes)
      std::cerr << "  have line " << note.line << " [" << note.message << "]\n";
  }
  CHECK(note_at(notes, line, message));
}

void expect_style(const std::string& text, const std::string& token, unsigned char want,
                  const char* what)
{
  const auto styles = codeit::highlight(codeit::Language::Action, text);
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

const char* kDow = R"ACT(; dow.act
; Convert YYYY-MM-DD to day of the week
; For the ACTION! language on Atari 8-bit computers
;
; Usage: Compile and run from the ACTION! monitor.
; Enter dates in the form 1979-01-01
; Press RETURN on a blank line to exit.

MODULE

BYTE ARRAY inbuf(20)

; Print the day name for a given dow value
; 0=Sunday ... 6=Saturday
PROC PrintDayName(BYTE dow)
  IF dow=0 THEN
    PrintE("Sunday")
  ELSEIF dow=1 THEN
    PrintE("Monday")
  ELSEIF dow=2 THEN
    PrintE("Tuesday")
  ELSEIF dow=3 THEN
    PrintE("Wednesday")
  ELSEIF dow=4 THEN
    PrintE("Thursday")
  ELSEIF dow=5 THEN
    PrintE("Friday")
  ELSE
    PrintE("Saturday")
  FI
RETURN

; Classic Zeller-derived formula for Gregorian calendar.
; Returns 0=Sunday, 1=Monday, ... 6=Saturday
BYTE FUNC DayOfWeek(CARD year BYTE month day)
  BYTE ARRAY t(12)=[0 3 2 5 0 3 5 1 4 6 2 4]
  CARD y
  BYTE m

  y = year
  m = month

  IF m < 3 THEN
    y ==- 1
  FI

  RETURN ((y + y/4 - y/100 + y/400 + t(m-1) + day) MOD 7)
RETURN

PROC MAIN()
  CARD y
  BYTE m, d, dow, len

  PrintE("ACTION! Day of Week Calculator")
  PrintE("------------------------------")
  PrintE("Enter date as YYYY-MM-DD")
  PrintE("Press RETURN alone to quit")
  PutE()

  DO
    Print("Date> ")
    InputS(inbuf)
    len = inbuf(0)

    IF len = 0 THEN
      EXIT
    FI

    IF len # 10 THEN
      PrintE("  Invalid. Please use exactly YYYY-MM-DD")
    ELSE
      ; Parse fixed format YYYY-MM-DD
      ; After InputS: inbuf(0)=length, characters start at inbuf(1)
      y = (inbuf(1) - '0') * 1000 +
          (inbuf(2) - '0') * 100 +
          (inbuf(3) - '0') * 10 +
          (inbuf(4) - '0')

      m = (inbuf(6) - '0') * 10 +
          (inbuf(7) - '0')

      d = (inbuf(9) - '0') * 10 +
          (inbuf(10) - '0')

      IF m = 0 OR m > 12 OR d = 0 OR d > 31 THEN
        PrintE("  Invalid month or day")
      ELSE
        dow = DayOfWeek(y, m, d)
        Print("  ")
        PrintDayName(dow)
      FI
    FI

    PutE()
  OD

  PrintE("Done.")
RETURN
)ACT";

}  // namespace

int main()
{
  CHECK(codeit::language_from_path("dow.act") == codeit::Language::Action);
  CHECK(codeit::language_from_path("/tmp/file.action") == codeit::Language::Action);
  CHECK(codeit::language_from_path("notes.txt") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("DOW.ACT") == codeit::Language::Plain);
  CHECK(std::string(codeit::language_name(codeit::Language::Action)) == "Action!");

  expect_clean(kDow, "dow.act");
  expect_clean("PROC Main()\nRETURN\n", "proc");
  expect_clean("BYTE FUNC DayOfWeek()\nRETURN\n", "byte func");
  expect_clean("BYTE ARRAY buf(20)\nBYTE POINTER p\nINT count\nCHAR ch\n", "types");
  expect_clean("PROC Main()\nPrintE(\"IF\")\nRETURN\n", "string if");
  expect_clean("IF x THEN FI\n", "one line if");
  expect_clean("DO\n  IF x THEN\n  FI\nOD\n", "nested");

  expect_note("PROC Main()\nIF x=0 THEN\nPrintE(\"Hi\")\nRETURN\n", 2, "IF without FI.", "open if");
  expect_note("DO\nPrintE(\"Hi\")\n", 1, "DO without OD.", "open do");
  expect_note("FI\n", 1, "FI without IF.", "bare fi");
  expect_note("OD\n", 1, "OD without DO.", "bare od");
  expect_note("ELSE\n", 1, "ELSE without IF.", "bare else");

  const auto elseif_notes = codeit::check_action("ELSEIF x THEN\n");
  CHECK(note_at(elseif_notes, 1, "ELSEIF without IF."));
  CHECK(!has_message(elseif_notes, "ELSEIF needs THEN."));

  const auto missing_then = codeit::check_action("IF x\nFI\n");
  CHECK(note_at(missing_then, 1, "IF needs THEN."));
  CHECK(!has_message(missing_then, "IF without FI."));
  CHECK(missing_then.size() == 1);

  expect_note("PROC\n", 1, "PROC needs a name.", "proc name");
  expect_note("FUNC\n", 1, "FUNC needs a name.", "func name");
  expect_note("BYTE\n", 1, "BYTE needs a name.", "byte name");
  expect_note("CARD\n", 1, "CARD needs a name.", "card name");
  expect_note("INT\n", 1, "INT needs a name.", "int name");
  expect_note("CHAR\n", 1, "CHAR needs a name.", "char name");
  expect_note("BYTE ARRAY\n", 1, "BYTE needs a name.", "array name");

  expect_style("PROC Main()\n", "PROC", codeit::kStyleKeyword, "proc keyword");
  expect_style("BYTE count\n", "BYTE", codeit::kStyleKeyword, "byte keyword");
  expect_style("MODULE\n", "MODULE", codeit::kStylePreprocessor, "module");
  expect_style("; hi\n", "; hi", codeit::kStyleComment, "comment");
  expect_style("PrintE(\"Hi\")\n", "Hi", codeit::kStyleString, "string");
  expect_style("BYTE n=$0A\n", "$0A", codeit::kStyleNumber, "hex");
  expect_style("PrintE(\"IF\")\n", "IF", codeit::kStyleString, "if in string");

  return suite_test::done("m23-action");
}
