/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <string_view>

namespace codeit {

enum class TokenKind { Cbm2 };

/* A `.prg` file is a Commodore BASIC 2.0 token program. `.PRG` stays Plain.
 * The listing is ASCII with LF. Saving that buffer writes text. */
bool token_kind(const std::string& path, TokenKind& kind);
/* False when the bytes are not that token file. `listing` is left unchanged. */
bool detokenize(TokenKind kind, std::string_view bytes, std::string& listing);

}  // namespace codeit
