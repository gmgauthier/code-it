/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace codeit {

/* One mark for every eight columns, up to eight marks. A blank line has none. */

inline constexpr int kMinimapColumns = 8;
inline constexpr int kMinimapStyle = 40;

inline std::string minimap_bar(std::string_view line)
{
  std::size_t columns = 0;
  for (char byte : line) {
    if (byte == '\n' || byte == '\r')
      break;
    ++columns;
  }
  if (columns == 0)
    return {};
  std::size_t blocks = (columns + 7) / 8;
  if (blocks > static_cast<std::size_t>(kMinimapColumns))
    blocks = static_cast<std::size_t>(kMinimapColumns);
  return std::string(blocks, '#');
}

}  // namespace codeit
