/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>

namespace codeit {

enum class Language {
  Plain,
  C89,
  Cpp,
  Make,
  Markdown,
  Python,
  JavaScript,
  TypeScript,
  Ruby,
  CSharp,
  Java,
  Go,
  Rust,
  Php,
  Kotlin,
  Swift,
  Dart,
  Lua,
  Perl,
  Shell,
  Sql,
  Html,
  Css,
  Json,
  Xml,
  Yaml,
  Toml,
  AtariBasic,
  Mos6502,
  Action,
  M68000,
  RMaker,
  Cbm2,
  Applesoft,
  TurboBasic,
  Cbm35,
  Cbm7
};

const char* language_name(Language language);
Language language_from_path(const std::string& path);

}  // namespace codeit
