/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "language.hpp"

#include <string>
#include <vector>

namespace codeit {

struct Symbol {
  std::string name;
  std::string kind;
  int line = 1;
};

std::vector<Symbol> scan_symbols(Language language, const std::string& text,
                                 const std::vector<unsigned char>& styles);
std::vector<Symbol> parse_ctags(const std::string& output);
std::vector<Symbol> symbols_from_ctags(const std::string& path);

}  // namespace codeit
