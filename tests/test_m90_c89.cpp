/* SPDX-License-Identifier: Unlicense */

#include "c89.hpp"
#include "check.hpp"

#include <iostream>
#include <string>

namespace {

bool note_at(const codeit::C89Report& report, int line, const char* message)
{
  for (const auto& note : report.notes) {
    if (note.line == line && note.message == message)
      return true;
  }
  return false;
}

const codeit::C89Struct* find_struct(const codeit::C89Report& report, const char* name)
{
  for (const auto& item : report.structs) {
    if (item.name == name)
      return &item;
  }
  return nullptr;
}

void expect_sizes(const codeit::C89Report& report, const char* name, int intel, int st, int amiga,
                  int mac, const char* what)
{
  const auto* item = find_struct(report, name);
  if (item == nullptr) {
    std::cerr << what << " missing struct " << name << "\n";
    CHECK(item != nullptr);
    return;
  }
  if (item->size.intel8086 != intel || item->size.atari_st != st || item->size.amiga != amiga ||
      item->size.macintosh != mac) {
    std::cerr << what << " sizes " << item->size.intel8086 << " " << item->size.atari_st << " "
              << item->size.amiga << " " << item->size.macintosh << " want " << intel << " " << st
              << " " << amiga << " " << mac << "\n";
  }
  CHECK(item->size.intel8086 == intel);
  CHECK(item->size.atari_st == st);
  CHECK(item->size.amiga == amiga);
  CHECK(item->size.macintosh == mac);
}

}  // namespace

int main()
{
  const char* pair = "struct Pair { char a; char b; };\n";
  const auto plain = codeit::check_c89(pair);
  expect_sizes(plain, "Pair", 2, 4, 2, 2, "default pair");
  CHECK(note_at(plain, 1, "That struct's size differs."));

  const char* gst_pair =
      "struct Pair { char a; char b; };\n"
      "#pragma gst\n";
  const auto gst = codeit::check_c89(gst_pair, codeit::CModel::AtariSt);
  expect_sizes(gst, "Pair", 2, 2, 2, 2, "gst pair");
  CHECK(gst.notes.empty());

  const char* spaced = "  #  pragma   gst  \nstruct Pair { char a; char b; };\n";
  const auto spaced_gst = codeit::check_c89(spaced);
  expect_sizes(spaced_gst, "Pair", 2, 2, 2, 2, "spaced pragma");
  CHECK(spaced_gst.notes.empty());

  const auto upper = codeit::check_c89("#pragma GST\nstruct Pair { char a; char b; };\n");
  expect_sizes(upper, "Pair", 2, 4, 2, 2, "uppercase gst");
  CHECK(note_at(upper, 2, "That struct's size differs."));

  const auto extra = codeit::check_c89("#pragma gst extra\nstruct Pair { char a; char b; };\n");
  expect_sizes(extra, "Pair", 2, 4, 2, 2, "extra word");

  const auto commented = codeit::check_c89("/* #pragma gst */\nstruct Pair { char a; char b; };\n");
  expect_sizes(commented, "Pair", 2, 4, 2, 2, "commented pragma");

  for (const auto model :
       {codeit::CModel::Intel8086, codeit::CModel::Amiga, codeit::CModel::Macintosh}) {
    const auto ignored = codeit::check_c89(gst_pair, model);
    expect_sizes(ignored, "Pair", 2, 4, 2, 2, "other pin");
    CHECK(note_at(ignored, 1, "That struct's size differs."));
  }

  const char* one = "struct One { int a; };\n";
  expect_sizes(codeit::check_c89(one), "One", 2, 2, 4, 4, "default int");
  const auto gst_one = codeit::check_c89("#pragma gst\nstruct One { int a; };\n");
  expect_sizes(gst_one, "One", 2, 4, 4, 4, "gst int");
  CHECK(note_at(gst_one, 2, "That struct's size differs."));
  expect_sizes(
      codeit::check_c89("#pragma gst\nstruct One { int a; };\n", codeit::CModel::Intel8086), "One",
      2, 2, 4, 4, "8086 ignores gst int");

  const char* wide =
      "struct Wide {\n"
      "  int a;\n"
      "  char *p;\n"
      "};\n";
  expect_sizes(codeit::check_c89(wide), "Wide", 4, 6, 8, 8, "default wide");
  const auto gst_wide = codeit::check_c89(std::string("#pragma gst\n") + wide);
  expect_sizes(gst_wide, "Wide", 4, 8, 8, 8, "gst wide");

  const char* rec =
      "struct Rec {\n"
      "  char a;\n"
      "  char *p;\n"
      "};\n";
  expect_sizes(codeit::check_c89(rec), "Rec", 4, 6, 8, 8, "default rec");
  const auto gst_rec = codeit::check_c89(std::string("#pragma gst\n") + rec);
  expect_sizes(gst_rec, "Rec", 4, 8, 8, 8, "gst rec");

  const char* slow =
      "struct Slow {\n"
      "  char a;\n"
      "  long b;\n"
      "};\n";
  expect_sizes(codeit::check_c89(slow), "Slow", 6, 6, 8, 8, "default long");
  const auto gst_slow = codeit::check_c89(std::string("#pragma gst\n") + slow);
  expect_sizes(gst_slow, "Slow", 6, 8, 8, 8, "gst long");

  const auto stored = codeit::check_c89(
      "#pragma gst\n"
      "char *p;\n"
      "int n = p;\n");
  CHECK(note_at(stored, 3, "A pointer does not fit in an int."));

  const auto far = codeit::check_c89("#pragma gst\nchar far *p;\n", codeit::CModel::AtariSt);
  CHECK(note_at(far, 2, "That needs the 8086."));
  const auto far_pc = codeit::check_c89("#pragma gst\nchar far *p;\n", codeit::CModel::Intel8086);
  CHECK(far_pc.notes.empty());

  const auto chip = codeit::check_c89("#pragma gst\n__chip char buf;\n", codeit::CModel::AtariSt);
  CHECK(note_at(chip, 2, "That needs the Amiga."));
  const auto chip_amiga =
      codeit::check_c89("#pragma gst\n__chip char buf;\n", codeit::CModel::Amiga);
  CHECK(chip_amiga.notes.empty());

  const char* flagged =
      "#pragma gst\n"
      "char *p;\n"
      "void mark(void)\n"
      "{\n"
      "    p = p | 0x80000000;\n"
      "}\n";
  const auto mac_flag = codeit::check_c89(flagged, codeit::CModel::Macintosh);
  CHECK(note_at(mac_flag, 5, "That uses the high byte of a pointer."));
  CHECK(mac_flag.notes.size() == 1);
  const auto st_flag = codeit::check_c89(flagged, codeit::CModel::AtariSt);
  CHECK(st_flag.notes.empty());

  return suite_test::done("m90-c89");
}
