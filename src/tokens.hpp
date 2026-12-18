/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <string_view>

namespace codeit {

enum class TokenKind { Cbm2, Applesoft, Atari, Turbo };

/* A `.prg` file is a Commodore BASIC 2.0 token program. A `.apt` file is an
 * Applesoft token program. A `.abt` file is an Atari BASIC SAVE file. A `.tbt`
 * file is a Turbo-BASIC XL SAVE file, listed with the Atari words plus the
 * Turbo-BASIC XL words. `.PRG`, `.APT`, `.ABT`, and `.TBT` stay Plain. The
 * listing is ASCII with LF. Saving that buffer writes text. */
bool token_kind(const std::string& path, TokenKind& kind);
/* False when the bytes are not that token file. `listing` is left unchanged. */
bool detokenize(TokenKind kind, std::string_view bytes, std::string& listing);

}  // namespace codeit
