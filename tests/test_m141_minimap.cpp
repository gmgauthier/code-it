/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "minimap.hpp"

#include <string>

int main()
{
  CHECK(codeit::minimap_bar("").empty());
  CHECK(codeit::minimap_bar("\n").empty());
  CHECK(codeit::minimap_bar("a") == "#");
  CHECK(codeit::minimap_bar("12345678") == "#");
  CHECK(codeit::minimap_bar("123456789") == "##");
  CHECK(codeit::minimap_bar(std::string(64, 'x')) == "########");
  CHECK(codeit::minimap_bar(std::string(80, 'x')) == "########");
  CHECK(codeit::minimap_bar("int a;\r").size() < codeit::minimap_bar("int longer_name(void);").size());

  return suite_test::done("m141-minimap");
}
