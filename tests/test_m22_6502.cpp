/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "highlight.hpp"
#include "language.hpp"
#include "mos6502.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

bool note_at(const std::vector<codeit::AsmNote>& notes, int line, const char* message)
{
  for (const auto& note : notes) {
    if (note.line == line && note.message == message)
      return true;
  }
  return false;
}

void expect_clean(const std::string& text, const char* what)
{
  const auto notes = codeit::check_mos6502(text);
  if (!notes.empty()) {
    std::cerr << what << " line " << notes[0].line << " [" << notes[0].message << "]\n";
  }
  CHECK(notes.empty());
}

void expect_style(const std::string& text, const std::string& token, unsigned char want,
                  const char* what)
{
  const auto styles = codeit::highlight(codeit::Language::Mos6502, text);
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
  CHECK(codeit::language_from_path("vblank.s65") == codeit::Language::Mos6502);
  CHECK(codeit::language_from_path("/tmp/snippet.m65") == codeit::Language::Mos6502);
  CHECK(codeit::language_from_path("cart.asm") == codeit::Language::Plain);
  CHECK(std::string(codeit::language_name(codeit::Language::Mos6502)) == "6502");

  expect_clean(
      "; MOS 6502\n"
      "reset:\n"
      "        cld\n"
      "        lda #$00\n"
      "        sta $d01a\n"
      "vwait:  lda $d40b\n"
      "        cmp #120\n"
      "        bcc vwait\n"
      "        rts\n",
      "vblank");

  expect_clean(
      "10 ; MAC/65 snippet\n"
      "20 *= $0600\n"
      "30 START LDA #0\n"
      "40      STA $D01A\n"
      "50      .BYTE 123,$45\n"
      "60      .BYTE \"HELLO\"\n"
      "70      CMP #'A\n"
      "80      .IF .DEF START\n"
      "90      JSR START\n"
      "100     .ENDIF\n"
      "110     RTS\n"
      "120 .END\n",
      "mac65");

  expect_clean("LABEL = $4000\n LDA LABEL\n ASL A\n ASL\n LDX $10,Y\n LDA (PTR,X)\n LDA (PTR),Y\n JMP "
               "($FFFC)\n",
               "modes");

  const auto store = codeit::check_mos6502(" STA #$01\n");
  CHECK(store.size() == 1);
  CHECK(note_at(store, 1, "That addressing mode is not legal."));

  const auto stx = codeit::check_mos6502(" STX $10,X\n");
  CHECK(note_at(stx, 1, "That addressing mode is not legal."));

  const auto bare = codeit::check_mos6502(" LDA\n");
  CHECK(note_at(bare, 1, "That addressing mode is not legal."));

  const auto unknown = codeit::check_mos6502(" LAX #$01\n");
  CHECK(note_at(unknown, 1, "Unknown mnemonic."));

  const auto bra = codeit::check_mos6502(" BRA NEXT\n NEXT RTS\n");
  CHECK(bra.size() == 1);
  CHECK(note_at(bra, 1, "That needs the 65C02."));

  const auto later = codeit::check_mos6502(" BRA NEXT\n .OPT 65C02\n NEXT RTS\n");
  CHECK(later.size() == 1);
  CHECK(note_at(later, 1, "That needs the 65C02."));

  expect_clean(" .OPT 65C02\n BRA NEXT\n NEXT RTS\n STZ $80\n INC A\n BIT #$80\n JMP ($FFFC,X)\n LDA "
               "(PTR)\n",
               "cmos");

  const auto rockwell = codeit::check_mos6502(" .OPT 65C02\n BBR 0,$10,NEXT\n");
  CHECK(note_at(rockwell, 2, "Unknown mnemonic."));

  const auto macro = codeit::check_mos6502(".MACRO ADD\n LDA %1\n.ENDM\n ADD #$02\n LDA #$01\n");
  CHECK(macro.size() == 2);
  CHECK(note_at(macro, 1, "Unchecked."));
  CHECK(note_at(macro, 4, "Unchecked."));

  const std::string painted = " lda #$00 ; hi\n .BYTE $d01a\n";
  expect_style(painted, "lda", codeit::kStyleKeyword, "opcode");
  expect_style(painted, "; hi", codeit::kStyleComment, "comment");
  expect_style(painted, "BYTE", codeit::kStylePreprocessor, "directive");
  expect_style(painted, "$d01a", codeit::kStyleNumber, "hex");

  return suite_test::done("m22-6502");
}
