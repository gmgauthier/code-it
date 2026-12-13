/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <string_view>

namespace codeit {

enum class Encoding { Utf8, Latin1 };
enum class LineEnding { Lf, Cr, Crlf };

/* UTF-8 text with the line endings kept as they were read.
 * Strict UTF-8 stays UTF-8. Anything else is Latin-1.
 * A leading UTF-8 BOM is recorded and written back. */
struct TextFile {
  std::string text;
  Encoding encoding = Encoding::Utf8;
  LineEnding ending = LineEnding::Lf;
  bool bom = false;

  static TextFile from_bytes(std::string_view bytes);
  /* False when Latin-1 cannot hold a codepoint. `out` is left unchanged. */
  bool to_bytes(std::string& out) const;
};

}  // namespace codeit
