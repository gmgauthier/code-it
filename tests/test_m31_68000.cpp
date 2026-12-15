/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "highlight.hpp"
#include "language.hpp"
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
  if (!notes.empty()) {
    std::cerr << what << " line " << notes[0].line << " [" << notes[0].message << "]\n";
  }
  CHECK(notes.empty());
}

void expect_style(const std::string& text, const std::string& token, unsigned char want,
                  const char* what)
{
  const auto styles = codeit::highlight(codeit::Language::M68000, text);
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
  CHECK(codeit::language_from_path("boot.s68") == codeit::Language::M68000);
  CHECK(codeit::language_from_path("/tmp/rom.S68") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("cart.asm") == codeit::Language::Plain);
  CHECK(std::string(codeit::language_name(codeit::Language::M68000)) == "68000");

  expect_clean(
      "; Motorola / Devpac\n"
      "start:\n"
      "        move.l  d0,d1\n"
      "        move.l  a0,a1\n"
      "        move.b  (a0)+,d2\n"
      "        move.w  -(a1),d3\n"
      "        move.l  4(a0),d4\n"
      "        move.l  (4,a0),d4\n"
      "        move.l  2(a0,d1.w),d5\n"
      "        move.l  (2,a0,d1.l),d5\n"
      "        move.l  abs.w,d6\n"
      "        move.l  abs.l,d6\n"
      "        move.l  start(pc),d0\n"
      "        move.l  (start,pc,d1.w),d0\n"
      "        move.l  #100,d0\n"
      "        moveq   #-1,d0\n"
      "        moveq   #$80,d1\n"
      "        addq.w  #8,d0\n"
      "        addq.l  #1,a0\n"
      "        subq.b  #1,d0\n"
      "        lea     start(pc),a0\n"
      "        pea     (a0)\n"
      "        jsr     (a6)\n"
      "        jmp     start\n"
      "        clr.l   (a0)\n"
      "        tst.w   d0\n"
      "        cmp.l   a0,d0\n"
      "        cmp.l   #1,d0\n"
      "        add.l   d0,d1\n"
      "        add.l   d0,(a0)\n"
      "        add.l   d0,a1\n"
      "        addi.l  #1,(a0)\n"
      "        andi.b  #$fe,ccr\n"
      "        ori.w   #$2000,sr\n"
      "        asl.l   #1,d0\n"
      "        asl.w   (a0)\n"
      "        btst    #0,d0\n"
      "        btst    d0,abs\n"
      "        bset    #1,(a0)\n"
      "        movem.l d0-d7/a0-a6,-(sp)\n"
      "        movem.l (sp)+,d0-d7/a0-a6\n"
      "        movep.w d0,0(a0)\n"
      "        link    a6,#-8\n"
      "        unlk    a6\n"
      "        exg     d0,a0\n"
      "        ext.l   d0\n"
      "        swap    d0\n"
      "        addx.l  d0,d1\n"
      "        abcd    -(a0),-(a1)\n"
      "        cmpm.b  (a0)+,(a1)+\n"
      "        chk.w   (a0),d0\n"
      "        divu.w  (a0),d0\n"
      "        muls.w  #3,d0\n"
      "        trap    #1\n"
      "        stop    #$2700\n"
      "        bra.s   start\n"
      "        bne.w   start\n"
      "        dbf     d0,start\n"
      "        seq     d0\n"
      "        nop\n"
      "        rts\n"
      "        dc.b    \"Hi\",0\n"
      "        dc.w    $1234\n"
      "        ds.b    16\n"
      "        even\n"
      "        end\n",
      "listing");

  const auto size = codeit::check_m68000(" move.q d0,d1\n");
  CHECK(note_at(size, 1, "That size is not legal."));

  const auto bra_b = codeit::check_m68000(" bra.b loop\n");
  CHECK(note_at(bra_b, 1, "That size is not legal."));

  const auto pc = codeit::check_m68000(" move.l d0,label(pc)\n");
  CHECK(note_at(pc, 1, "That addressing mode is not legal."));

  const auto addq = codeit::check_m68000(" addq.w #9,d0\n");
  CHECK(note_at(addq, 1, "That immediate is out of range."));

  const auto zero = codeit::check_m68000(" addq.w #0,d0\n");
  CHECK(note_at(zero, 1, "That immediate is out of range."));

  expect_clean(" addq.w #1,d0\n addq.l #8,sp\n bra.s far\n bra.w far\n", "distance");

  const auto movec = codeit::check_m68000(" movec d0,vbr\n");
  CHECK(note_at(movec, 1, "That needs the 68010."));

  const auto from_ccr = codeit::check_m68000(" move.w ccr,d0\n");
  CHECK(note_at(from_ccr, 1, "That needs the 68010."));

  const auto later010 = codeit::check_m68000(" movec d0,vbr\n opt p=68010\n movec d0,vbr\n");
  CHECK(later010.size() == 1);
  CHECK(note_at(later010, 1, "That needs the 68010."));

  expect_clean(" machine mc68010\n movec d0,vbr\n move.w ccr,d0\n rtd #4\n", "cpu10");

  const auto bra_l = codeit::check_m68000(" bra.l next\n");
  CHECK(note_at(bra_l, 1, "That needs the 68020."));

  const auto mul = codeit::check_m68000(" muls.l (a0),d0\n");
  CHECK(note_at(mul, 1, "That needs the 68020."));

  const auto scale = codeit::check_m68000(" move.l (a0,d1.w*4),d0\n");
  CHECK(note_at(scale, 1, "That needs the 68020."));

  const auto field = codeit::check_m68000(" bfset d0{0:8}\n");
  CHECK(note_at(field, 1, "That needs the 68020."));

  const auto tst_an = codeit::check_m68000(" tst.l a0\n");
  CHECK(note_at(tst_an, 1, "That needs the 68020."));

  expect_clean(
      " opt p=68020\n"
      " bra.l next\n"
      " muls.l (a0),d0\n"
      " move.l (a0,d1.w*4),d0\n"
      " move.l d0,(a0,d1.l*2)\n"
      " bfset d0{0:8}\n"
      " tst.l a0\n"
      " ext.b d0\n"
      " link.l a6,#-8\n"
      "next nop\n",
      "cpu20");

  const auto still = codeit::check_m68000(" opt p=68020\n move.l d0,label(pc)\n addq.w #9,d0\n");
  CHECK(note_at(still, 2, "That addressing mode is not legal."));
  CHECK(note_at(still, 3, "That immediate is out of range."));

  const auto hidden = codeit::check_m68000(
      " mac macro\n move.l \\1,d0\n opt p=68010\n endm\n mac a0\n movec d0,vbr\n");
  CHECK(note_at(hidden, 1, "Unchecked."));
  CHECK(note_at(hidden, 5, "Unchecked."));
  CHECK(note_at(hidden, 6, "That needs the 68010."));
  CHECK(hidden.size() == 3);

  const auto unknown = codeit::check_m68000(" lax.l d0,d1\n");
  CHECK(note_at(unknown, 1, "Unknown mnemonic."));

  expect_style(" move.l d0,d1 ; keep\n", "move.l", codeit::kStyleKeyword, "mnemonic");
  expect_style(" move.l d0,d1 ; keep\n", "; keep", codeit::kStyleComment, "comment");
  expect_style(" dc.b $1\n", "dc.b", codeit::kStylePreprocessor, "directive");
  expect_style(" dc.b $1\n", "$1", codeit::kStyleNumber, "hex");
  expect_style("* comment\n", "* comment", codeit::kStyleComment, "star");

  return suite_test::done("m31-68000");
}
