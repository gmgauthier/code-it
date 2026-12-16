/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* 8086 small Lattice, Atari ST Alcyon and Megamax, Amiga SAS/C. The pin
   selects which vendor words are legal. Sizes are compared across all three. */
enum class CModel { Intel8086, AtariSt, Amiga };

struct C89Note {
  int line = 0;
  std::string message;
};

struct C89Size {
  int intel8086 = 0;
  int atari_st = 0;
  int amiga = 0;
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
