/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>

namespace codeit {

enum class Language { Plain, C89, Cpp, Make, Markdown };

const char* language_name(Language language);
Language language_from_path(const std::string& path);

}  // namespace codeit
