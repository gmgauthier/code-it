/* SPDX-License-Identifier: Unlicense */

#pragma once

namespace codeit {

/* The extra caret's line, counting from 1. It sits on the next line.
 * On the last line of a longer file it sits on line 1. */

inline int extra_caret_line(int current_line, int line_count)
{
  if (line_count < 1)
    return 1;
  if (current_line < 1)
    current_line = 1;
  if (current_line > line_count)
    current_line = line_count;
  if (current_line < line_count)
    return current_line + 1;
  if (line_count > 1)
    return 1;
  return 1;
}

}  // namespace codeit
