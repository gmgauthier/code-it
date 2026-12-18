/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "atari_basic.hpp"
#include "language.hpp"

#include <string>
#include <vector>

namespace codeit {

enum class BasicDialect { Cbm2, Applesoft, Turbo, Cbm35, Cbm7 };

/* ASCII listing. Notes use editor lines, starting at 1.
 * Commodore BASIC 2.0 allows 80 characters. A one-letter abbreviation is
 * accepted when only one statement starts with that letter.
 * Applesoft allows 239 characters. Integer BASIC stays out. There is no ELSE.
 * Turbo-BASIC XL allows 120 characters. Period abbreviations and a dot remark
 * match Atari BASIC. A `.aba` file stays Atari BASIC.
 * BASIC 3.5 allows 80 characters and accepts ELSE. DO needs LOOP.
 * BASIC 7.0 allows 80 characters. SPRITE and SLEEP are clean there and unknown
 * on 3.5. */
std::vector<BasicNote> check_basic(const std::string& text, BasicDialect dialect);
std::vector<unsigned char> highlight_basic(const std::string& text, BasicDialect dialect);

bool is_basic(Language language);
BasicDialect basic_dialect(Language language);

}  // namespace codeit
