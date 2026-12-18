/* SPDX-License-Identifier: Unlicense */

#include "carets.hpp"
#include "check.hpp"

int main()
{
  CHECK(codeit::extra_caret_line(1, 10) == 2);
  CHECK(codeit::extra_caret_line(9, 10) == 10);
  CHECK(codeit::extra_caret_line(10, 10) == 1);
  CHECK(codeit::extra_caret_line(1, 1) == 1);
  CHECK(codeit::extra_caret_line(0, 5) == 2);
  CHECK(codeit::extra_caret_line(9, 3) == 1);
  CHECK(codeit::extra_caret_line(-1, 0) == 1);
  CHECK(codeit::extra_caret_line(4, 4) == 1);

  return suite_test::done("m140-carets");
}
