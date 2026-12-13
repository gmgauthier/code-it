/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "language.hpp"

#include <string>
#include <vector>

namespace codeit {

constexpr unsigned char kStyleDefault = 0;
constexpr unsigned char kStyleComment = 1;
constexpr unsigned char kStyleString = 2;
constexpr unsigned char kStyleKeyword = 3;
constexpr unsigned char kStyleNumber = 4;
constexpr unsigned char kStylePreprocessor = 5;
constexpr unsigned char kStyleHeading = 6;
constexpr unsigned char kStyleCode = 7;

/* One style byte per document byte. */
std::vector<unsigned char> highlight(Language language, const std::string& text);

}  // namespace codeit
