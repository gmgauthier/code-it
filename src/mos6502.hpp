/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

struct AsmNote {
  int line = 0;
  std::string message;
};

/* NMOS 6502, plus 65C02 after the file says `.OPT 65C02`. Notes use editor lines. */
std::vector<AsmNote> check_mos6502(const std::string& text);
std::vector<unsigned char> highlight_mos6502(const std::string& text);

}  // namespace codeit
