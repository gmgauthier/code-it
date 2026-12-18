/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* 8086 small Lattice, Atari ST Alcyon and Megamax, Amiga SAS/C, and
   Macintosh 128/512. The pin selects which vendor words are legal, and the
   high byte of a pointer is reported on the Macintosh pin. Sizes are compared
   across all four. */
enum class CModel { Intel8086, AtariSt, Amiga, Macintosh };

struct C89Note {
  int line = 0;
  std::string message;
};

struct C89Size {
  int intel8086 = 0;
  int atari_st = 0;
  int amiga = 0;
  int macintosh = 0;
};

struct C89Struct {
  std::string name;
  C89Size size;
};

struct C89Report {
  std::vector<C89Note> notes;
  std::vector<C89Struct> structs;
};

C89Report check_c89(const std::string& text, CModel model = CModel::AtariSt);

}  // namespace codeit
