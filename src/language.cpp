/* SPDX-License-Identifier: Unlicense */

#include "language.hpp"

namespace codeit {
namespace {

std::string extension_of(const std::string& path)
{
  const auto slash = path.find_last_of('/');
  const std::string base = slash == std::string::npos ? path : path.substr(slash + 1);
  const auto dot = base.find_last_of('.');
  if (dot == std::string::npos || dot == 0)
    return {};
  return base.substr(dot);
}

std::string basename_of(const std::string& path)
{
  const auto slash = path.find_last_of('/');
  if (slash == std::string::npos)
    return path;
  return path.substr(slash + 1);
}

}  // namespace

struct Named {
  Language language;
  const char* name;
};

const Named kNames[] = {
    {Language::Plain, "Plain"},
    {Language::C89, "C89"},
    {Language::Cpp, "C++"},
    {Language::Make, "Make"},
    {Language::Markdown, "Markdown"},
    {Language::Python, "Python"},
    {Language::JavaScript, "JavaScript"},
    {Language::TypeScript, "TypeScript"},
    {Language::Ruby, "Ruby"},
    {Language::CSharp, "C#"},
    {Language::Java, "Java"},
    {Language::Go, "Go"},
    {Language::Rust, "Rust"},
    {Language::Php, "PHP"},
    {Language::Kotlin, "Kotlin"},
    {Language::Swift, "Swift"},
    {Language::Dart, "Dart"},
    {Language::Lua, "Lua"},
    {Language::Perl, "Perl"},
    {Language::Shell, "Shell"},
    {Language::Sql, "SQL"},
    {Language::Html, "HTML"},
    {Language::Css, "CSS"},
    {Language::Json, "JSON"},
    {Language::Xml, "XML"},
    {Language::Yaml, "YAML"},
    {Language::Toml, "TOML"},
    {Language::AtariBasic, "Atari BASIC"},
    {Language::Mos6502, "6502"},
    {Language::Action, "Action!"},
    {Language::M68000, "68000"},
    {Language::RMaker, "RMaker"},
    {Language::Cbm2, "Commodore BASIC"},
    {Language::Applesoft, "Applesoft"},
    {Language::TurboBasic, "Turbo-BASIC XL"},
    {Language::Cbm35, "BASIC 3.5"},
    {Language::Cbm7, "BASIC 7.0"},
};

struct Ext {
  const char* text;
  Language language;
};

const Ext kBasenames[] = {
    {"Makefile", Language::Make}, {"makefile", Language::Make}, {"GNUmakefile", Language::Make},
    {"Rakefile", Language::Ruby}, {"Gemfile", Language::Ruby},
};

const Ext kExtensions[] = {
    {".c", Language::C89},          {".h", Language::C89},
    {".cpp", Language::Cpp},        {".cc", Language::Cpp},
    {".cxx", Language::Cpp},        {".hh", Language::Cpp},
    {".hpp", Language::Cpp},        {".hxx", Language::Cpp},
    {".C", Language::Cpp},          {".mk", Language::Make},
    {".md", Language::Markdown},    {".markdown", Language::Markdown},
    {".py", Language::Python},      {".pyw", Language::Python},
    {".pyi", Language::Python},     {".js", Language::JavaScript},
    {".mjs", Language::JavaScript}, {".cjs", Language::JavaScript},
    {".jsx", Language::JavaScript}, {".ts", Language::TypeScript},
    {".mts", Language::TypeScript}, {".cts", Language::TypeScript},
    {".tsx", Language::TypeScript}, {".rb", Language::Ruby},
    {".rake", Language::Ruby},      {".gemspec", Language::Ruby},
    {".cs", Language::CSharp},      {".java", Language::Java},
    {".go", Language::Go},          {".rs", Language::Rust},
    {".php", Language::Php},        {".phtml", Language::Php},
    {".kt", Language::Kotlin},      {".kts", Language::Kotlin},
    {".swift", Language::Swift},    {".dart", Language::Dart},
    {".lua", Language::Lua},        {".pl", Language::Perl},
    {".pm", Language::Perl},        {".sh", Language::Shell},
    {".bash", Language::Shell},     {".zsh", Language::Shell},
    {".sql", Language::Sql},        {".html", Language::Html},
    {".htm", Language::Html},       {".css", Language::Css},
    {".scss", Language::Css},       {".sass", Language::Css},
    {".json", Language::Json},      {".xml", Language::Xml},
    {".svg", Language::Xml},        {".yml", Language::Yaml},
    {".yaml", Language::Yaml},      {".toml", Language::Toml},
    {".aba", Language::AtariBasic}, {".abt", Language::AtariBasic},
    {".s65", Language::Mos6502},    {".m65", Language::Mos6502},
    {".act", Language::Action},     {".action", Language::Action},
    {".s68", Language::M68000},     {".r", Language::RMaker},
    {".cb2", Language::Cbm2},       {".prg", Language::Cbm2},
    {".aps", Language::Applesoft},  {".apt", Language::Applesoft},
    {".tbx", Language::TurboBasic}, {".tbt", Language::TurboBasic},
    {".cb35", Language::Cbm35},     {".cb7", Language::Cbm7},
};

Language match_text(const Ext* table, std::size_t count, const std::string& text)
{
  for (std::size_t i = 0; i < count; ++i) {
    if (text == table[i].text)
      return table[i].language;
  }
  return Language::Plain;
}

const char* language_name(Language language)
{
  for (const auto& item : kNames) {
    if (item.language == language)
      return item.name;
  }
  return "Plain";
}

Language language_from_path(const std::string& path)
{
  if (path.empty())
    return Language::Plain;
  const std::string base = basename_of(path);
  const Language named = match_text(kBasenames, sizeof(kBasenames) / sizeof(kBasenames[0]), base);
  if (named != Language::Plain)
    return named;
  const std::string ext = extension_of(path);
  return match_text(kExtensions, sizeof(kExtensions) / sizeof(kExtensions[0]), ext);
}

}  // namespace codeit
