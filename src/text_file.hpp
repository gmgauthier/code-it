/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <string_view>

namespace codeit {

enum class Encoding { Utf8, Latin1, Atascii, Petscii, Apple };
enum class LineEnding { Lf, Cr, Crlf, Atari, Petscii, Apple };

/* Strict UTF-8 stays UTF-8. A file that breaks lines with $9B, and has no
 * CR or LF, is ATASCII: those breaks are LF in the editor and $9B on disk.
 * PETSCII maps A–Z to $C1–$DA and a–z to $41–$5A, and breaks lines with $0D.
 * Apple high-bit text sets bit 7 on $20–$7E and breaks lines with $8D.
 * Anything else is Latin-1. A leading UTF-8 BOM is written back. */
struct TextFile {
  std::string text;
  Encoding encoding = Encoding::Utf8;
  LineEnding ending = LineEnding::Lf;
  bool bom = false;

  static TextFile from_bytes(std::string_view bytes);
  /* False when Latin-1 or ATASCII cannot hold a codepoint. `out` is left unchanged. */
  bool to_bytes(std::string& out) const;
};

}  // namespace codeit
