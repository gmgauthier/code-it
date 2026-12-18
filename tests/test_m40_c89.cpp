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

void expect_clean(const std::string& text, const char* what)
{
  for (const auto model : {codeit::CModel::Intel8086, codeit::CModel::AtariSt,
                           codeit::CModel::Amiga, codeit::CModel::Macintosh}) {
    const auto report = codeit::check_c89(text, model);
    if (!report.notes.empty()) {
      std::cerr << what << " line " << report.notes[0].line << " [" << report.notes[0].message
                << "]\n";
    }
    CHECK(report.notes.empty());
  }
}

}  // namespace

int main()
{
  const char* portable =
      "struct Rec {\n"
      "  char a;\n"
      "  char *p;\n"
      "};\n"
      "char *p;\n"
      "int n = p;\n";
  const auto report = codeit::check_c89(portable, codeit::CModel::AtariSt);
  CHECK(note_at(report, 1, "That struct's size differs."));
  CHECK(note_at(report, 6, "A pointer does not fit in an int."));
  const auto* rec = find_struct(report, "Rec");
  CHECK(rec != nullptr);
  if (rec != nullptr) {
    CHECK(rec->size.intel8086 == 4);
    CHECK(rec->size.atari_st == 6);
    CHECK(rec->size.amiga == 8);
    CHECK(rec->size.macintosh == 8);
  }

  const auto paired = codeit::check_c89("struct Pair { char a; char b; };\n");
  const auto* pair = find_struct(paired, "Pair");
  CHECK(pair != nullptr);
  if (pair != nullptr) {
    CHECK(pair->size.intel8086 == 2);
    CHECK(pair->size.atari_st == 4);
    CHECK(pair->size.amiga == 2);
    CHECK(pair->size.macintosh == 2);
  }

  const auto assigned = codeit::check_c89(
      "char *p;\n"
      "int main(void)\n"
      "{\n"
      "  int n;\n"
      "  n = p;\n"
      "  return 0;\n"
      "}\n");
  CHECK(note_at(assigned, 5, "A pointer does not fit in an int."));

  expect_clean(
      "char *p;\n"
      "long n = p;\n",
      "long holds a pointer");
  expect_clean(
      "int main(void)\n"
      "{\n"
      "  return 0;\n"
      "}\n",
      "empty function");

  const auto slashes = codeit::check_c89("int n; // note\n");
  CHECK(note_at(slashes, 1, "// is not C89."));

  const auto far = codeit::check_c89("char far *p;\n", codeit::CModel::AtariSt);
  CHECK(note_at(far, 1, "That needs the 8086."));
  const auto far_pc = codeit::check_c89("char far *p;\n", codeit::CModel::Intel8086);
  CHECK(far_pc.notes.empty());

  const auto chip = codeit::check_c89("__chip char buf;\n", codeit::CModel::AtariSt);
  CHECK(note_at(chip, 1, "That needs the Amiga."));
  const auto chip_amiga = codeit::check_c89("__chip char buf;\n", codeit::CModel::Amiga);
  CHECK(chip_amiga.notes.empty());

  const auto longer = codeit::check_c89("long long n;\n");
  CHECK(note_at(longer, 1, "That is not C89."));

  const char* flagged =
      "char *p;\n"
      "void mark(void)\n"
      "{\n"
      "    p = p | 0x80000000;\n"
      "}\n";
  const auto mac_flag = codeit::check_c89(flagged, codeit::CModel::Macintosh);
  CHECK(note_at(mac_flag, 4, "That uses the high byte of a pointer."));
  CHECK(mac_flag.notes.size() == 1);
  for (const auto model :
       {codeit::CModel::Intel8086, codeit::CModel::AtariSt, codeit::CModel::Amiga}) {
    const auto quiet = codeit::check_c89(flagged, model);
    CHECK(quiet.notes.empty());
  }

  const auto or_assign = codeit::check_c89(
      "char *p;\n"
      "void mark(void)\n"
      "{\n"
      "    p |= 0x01000000;\n"
      "}\n",
      codeit::CModel::Macintosh);
  CHECK(note_at(or_assign, 4, "That uses the high byte of a pointer."));

  expect_clean(
      "char *p;\n"
      "void mark(void)\n"
      "{\n"
      "    p = p | 0x00FFFFFF;\n"
      "    p = p || 0x80000000;\n"
      "}\n",
      "low byte and logical or");
  expect_clean(
      "int n;\n"
      "void mark(void)\n"
      "{\n"
      "    n = n | 0x80000000;\n"
      "}\n",
      "int keeps a high constant");

  return suite_test::done("m40-c89");
}
