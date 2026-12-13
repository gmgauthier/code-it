/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "clips.hpp"
#include "highlight.hpp"
#include "language.hpp"
#include "symbols.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>
#include <vector>

namespace {

void expect_name(codeit::Language language, const char* want)
{
  const std::string got = codeit::language_name(language);
  if (got != want)
    std::cerr << "language name got [" << got << "] want [" << want << "]\n";
  CHECK(got == want);
}

void expect_style(const std::string& text, codeit::Language language, const std::string& token,
                  unsigned char want, const char* what)
{
  const auto styles = codeit::highlight(language, text);
  CHECK(styles.size() == text.size());
  const auto at = text.find(token);
  if (at == std::string::npos)
    std::cerr << what << " missing [" << token << "]\n";
  CHECK(at != std::string::npos);
  if (at == std::string::npos)
    return;
  bool ok = true;
  for (std::size_t i = 0; i < token.size(); ++i) {
    if (styles[at + i] != want)
      ok = false;
  }
  if (!ok)
    std::cerr << what << " style " << static_cast<int>(styles[at]) << " want "
              << static_cast<int>(want) << "\n";
  CHECK(ok);
}

bool has_symbol(const std::vector<codeit::Symbol>& symbols, const std::string& name,
                const std::string& kind, int line)
{
  for (const auto& symbol : symbols) {
    if (symbol.name == name && symbol.kind == kind && symbol.line == line)
      return true;
  }
  return false;
}

bool named(const std::vector<codeit::Symbol>& symbols, const std::string& name)
{
  for (const auto& symbol : symbols) {
    if (symbol.name == name)
      return true;
  }
  return false;
}

std::vector<codeit::Symbol> symbols_of(codeit::Language language, const std::string& text)
{
  return codeit::scan_symbols(language, text, codeit::highlight(language, text));
}

}  // namespace

int main()
{
  CHECK(codeit::language_from_path("") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("Untitled") == codeit::Language::Plain);
  CHECK(codeit::language_from_path("/tmp/main.c") == codeit::Language::C89);
  CHECK(codeit::language_from_path("/tmp/main.h") == codeit::Language::C89);
  CHECK(codeit::language_from_path("/tmp/main.C") == codeit::Language::Cpp);
  CHECK(codeit::language_from_path("/tmp/main.cpp") == codeit::Language::Cpp);
  CHECK(codeit::language_from_path("/tmp/main.cc") == codeit::Language::Cpp);
  CHECK(codeit::language_from_path("/tmp/main.hpp") == codeit::Language::Cpp);
  CHECK(codeit::language_from_path("/tmp/Makefile") == codeit::Language::Make);
  CHECK(codeit::language_from_path("/tmp/rules.mk") == codeit::Language::Make);
  CHECK(codeit::language_from_path("/tmp/README.md") == codeit::Language::Markdown);
  CHECK(codeit::language_from_path("/tmp/README.markdown") == codeit::Language::Markdown);
  CHECK(codeit::language_from_path("/tmp/notes.txt") == codeit::Language::Plain);
  expect_name(codeit::Language::Plain, "Plain");
  expect_name(codeit::Language::C89, "C89");
  expect_name(codeit::Language::Cpp, "C++");
  expect_name(codeit::Language::Make, "Make");
  expect_name(codeit::Language::Markdown, "Markdown");

  const std::string plain = "int main\n";
  const auto plain_styles = codeit::highlight(codeit::Language::Plain, plain);
  CHECK(plain_styles.size() == plain.size());
  CHECK(plain_styles[0] == codeit::kStyleDefault);

  const std::string c89 = "int main(void)\n{\n  return 0;\n}\n";
  expect_style(c89, codeit::Language::C89, "int", codeit::kStyleKeyword, "c89 keyword");
  expect_style(c89, codeit::Language::C89, "return", codeit::kStyleKeyword, "c89 return");
  expect_style("// note\n", codeit::Language::C89, "// note", codeit::kStyleComment, "c89 line");
  expect_style("/* note */\n", codeit::Language::C89, "note", codeit::kStyleComment, "c89 block");
  expect_style("\"hi\"\n", codeit::Language::C89, "hi", codeit::kStyleString, "c89 string");
  expect_style("int x = 0x1F;\n", codeit::Language::C89, "0x1F", codeit::kStyleNumber, "c89 hex");
  expect_style("#include <stdio.h>\n", codeit::Language::C89, "#include",
               codeit::kStylePreprocessor, "c89 include");
  const std::string continued = "#define FOO \\\n  1\nint x;\n";
  expect_style(continued, codeit::Language::C89, "1", codeit::kStylePreprocessor, "c89 continue");
  expect_style(continued, codeit::Language::C89, "int", codeit::kStyleKeyword, "c89 after macro");
  expect_style("int x; # not\n", codeit::Language::C89, "# not", codeit::kStyleDefault, "c89 hash");

  const std::string cpp = "class Widget {\npublic:\n  bool ok;\n};\n// tail\n";
  expect_style(cpp, codeit::Language::Cpp, "class", codeit::kStyleKeyword, "cpp class");
  expect_style(cpp, codeit::Language::Cpp, "// tail", codeit::kStyleComment, "cpp comment");
  const std::string raw = "const char* s = R\"del( int )del\";\nint y;\n";
  expect_style(raw, codeit::Language::Cpp, "int )", codeit::kStyleString, "cpp raw");
  const auto raw_styles = codeit::highlight(codeit::Language::Cpp, raw);
  const auto y_at = raw.rfind("int");
  CHECK(y_at != std::string::npos);
  if (y_at != std::string::npos) {
    const bool y_ok = raw_styles[y_at] == codeit::kStyleKeyword;
    if (!y_ok)
      std::cerr << "cpp after raw style " << static_cast<int>(raw_styles[y_at]) << "\n";
    CHECK(y_ok);
  }

  const std::string make = "all: $(CC)\n\techo hi\n# note\nCFLAGS := -O2\ninclude bar.mk\n";
  expect_style(make, codeit::Language::Make, "all", codeit::kStyleHeading, "make target");
  expect_style(make, codeit::Language::Make, "$(CC)", codeit::kStylePreprocessor, "make var");
  expect_style(make, codeit::Language::Make, "echo", codeit::kStyleCode, "make recipe");
  expect_style(make, codeit::Language::Make, "# note", codeit::kStyleComment, "make comment");
  expect_style(make, codeit::Language::Make, "CFLAGS", codeit::kStyleDefault, "make assign");
  expect_style(make, codeit::Language::Make, "include", codeit::kStyleKeyword, "make include");

  const std::string markdown = "# Title\n\n```\ncode\n```\n\nplain `x` y\n";
  expect_style(markdown, codeit::Language::Markdown, "# Title", codeit::kStyleHeading, "md head");
  expect_style(markdown, codeit::Language::Markdown, "code", codeit::kStyleCode, "md fence");
  expect_style(markdown, codeit::Language::Markdown, "x", codeit::kStyleCode, "md tick");

  const auto main_fn = symbols_of(codeit::Language::C89, c89);
  CHECK(has_symbol(main_fn, "main", "function", 1));
  const auto types = symbols_of(codeit::Language::C89,
                                 "struct Point {\n  int x;\n};\nenum Color { RED };\nunion Bits {\n"
                                 "  int x;\n};\n");
  CHECK(has_symbol(types, "Point", "struct", 1));
  CHECK(has_symbol(types, "Color", "enum", 4));
  CHECK(has_symbol(types, "Bits", "union", 5));
  CHECK(!named(types, "RED"));
  const auto macros = symbols_of(codeit::Language::C89, "// #define HIDDEN 1\n#define SEEN 1\n");
  CHECK(has_symbol(macros, "SEEN", "macro", 2));
  CHECK(!named(macros, "HIDDEN"));
  const auto klass = symbols_of(codeit::Language::Cpp, "class Widget {\n};\nnamespace tools {\n}\n");
  CHECK(has_symbol(klass, "Widget", "class", 1));
  CHECK(has_symbol(klass, "tools", "namespace", 3));
  const auto hidden =
      symbols_of(codeit::Language::C89, "/* int hidden(void) { return 0; } */\nint shown(void) {\n"
                                         "  return 1;\n}\n");
  CHECK(!named(hidden, "hidden"));
  CHECK(has_symbol(hidden, "shown", "function", 2));
  const auto declared =
      symbols_of(codeit::Language::C89, "int declared(int x);\nint shown(void) { return 1; }\n");
  CHECK(!named(declared, "declared"));
  CHECK(has_symbol(declared, "shown", "function", 2));
  const auto target = symbols_of(codeit::Language::Make, "all: foo\n\techo\n");
  CHECK(has_symbol(target, "all", "target", 1));
  CHECK(!named(target, "echo"));
  const auto heading = symbols_of(codeit::Language::Markdown, "# Hello\n\n## Nested title\n");
  CHECK(has_symbol(heading, "Hello", "heading", 1));
  CHECK(has_symbol(heading, "Nested title", "heading", 3));

  const std::string tags =
      "!_TAG_FILE_FORMAT\t2\t/extended format/\n"
      "main\tsample.c\t1;\"\tf\n"
      "Point\tsample.h\t12;\"\ts\n"
      "nope\tsample.c\txx;\"\tf\n";
  const auto parsed = codeit::parse_ctags(tags);
  CHECK(parsed.size() == 2);
  CHECK(has_symbol(parsed, "main", "function", 1));
  CHECK(has_symbol(parsed, "Point", "struct", 12));
  CHECK(codeit::symbols_from_ctags("").empty());
  CHECK(codeit::symbols_from_ctags("/tmp/code-it-no-such-ctags-file").empty());

  struct Mark {
    const char* path;
    codeit::Language language;
    const char* name;
    const char* text;
    const char* token;
    unsigned char style;
    const char* what;
  };
  const Mark marks[] = {
      {"/tmp/a.py", codeit::Language::Python, "Python", "def run():\n  return 1\n", "def",
       codeit::kStyleKeyword, "py def"},
      {"/tmp/a.py", codeit::Language::Python, "Python", "def run():\n  return 1  # note\n", "# note",
       codeit::kStyleComment, "py note"},
      {"/tmp/a.py", codeit::Language::Python, "Python", "s = \"def\"\n", "def",
       codeit::kStyleString, "py string"},
      {"/tmp/a.py", codeit::Language::Python, "Python", "n = 42\n", "42", codeit::kStyleNumber,
       "py number"},
      {"/tmp/a.pyw", codeit::Language::Python, "Python", "pass\n", "pass", codeit::kStyleKeyword,
       "pyw"},
      {"/tmp/a.js", codeit::Language::JavaScript, "JavaScript", "function f() {}\n", "function",
       codeit::kStyleKeyword, "js function"},
      {"/tmp/a.js", codeit::Language::JavaScript, "JavaScript", "const s = `ok`;\n", "ok",
       codeit::kStyleString, "js tick"},
      {"/tmp/a.js", codeit::Language::JavaScript, "JavaScript", "interface Box {}\n", "interface",
       codeit::kStyleDefault, "js interface"},
      {"/tmp/a.jsx", codeit::Language::JavaScript, "JavaScript", "const n = 1;\n", "const",
       codeit::kStyleKeyword, "jsx"},
      {"/tmp/a.ts", codeit::Language::TypeScript, "TypeScript", "interface Box {}\n", "interface",
       codeit::kStyleKeyword, "ts interface"},
      {"/tmp/a.tsx", codeit::Language::TypeScript, "TypeScript", "// note\n", "// note",
       codeit::kStyleComment, "tsx"},
      {"/tmp/a.rb", codeit::Language::Ruby, "Ruby", "def run\nend\n", "def",
       codeit::kStyleKeyword, "rb def"},
      {"/tmp/Gemfile", codeit::Language::Ruby, "Ruby", "gem \"hi\" # note\n", "# note",
       codeit::kStyleComment, "gemfile"},
      {"/tmp/a.cs", codeit::Language::CSharp, "C#", "class Box { }\n", "class",
       codeit::kStyleKeyword, "cs class"},
      {"/tmp/a.java", codeit::Language::Java, "Java", "class Box { char c = 'z'; } // note\n",
       "class", codeit::kStyleKeyword, "java class"},
      {"/tmp/a.java", codeit::Language::Java, "Java", "class Box { char c = 'z'; } // note\n", "z",
       codeit::kStyleString, "java char"},
      {"/tmp/a.java", codeit::Language::Java, "Java", "class Box { char c = 'z'; } // note\n",
       "// note", codeit::kStyleComment, "java note"},
      {"/tmp/a.go", codeit::Language::Go, "Go", "func main() {\n\ts := `package`\n}\n", "func",
       codeit::kStyleKeyword, "go func"},
      {"/tmp/a.go", codeit::Language::Go, "Go", "func main() {\n\ts := `package`\n}\n", "package",
       codeit::kStyleString, "go raw"},
      {"/tmp/a.rs", codeit::Language::Rust, "Rust", "let s = r#\"say \"x\"\"#;\nfn main() {}\n",
       "x", codeit::kStyleString, "rust raw"},
      {"/tmp/a.rs", codeit::Language::Rust, "Rust", "let s = r#\"say \"x\"\"#;\nfn main() {}\n",
       "fn", codeit::kStyleKeyword, "rust fn"},
      {"/tmp/a.php", codeit::Language::Php, "PHP",
       "<p>hi</p>\n<?php\nfunction f() {\n  return \"ok\";\n}\n?>\n", "function",
       codeit::kStyleKeyword, "php function"},
      {"/tmp/a.php", codeit::Language::Php, "PHP",
       "<p>hi</p>\n<?php\nfunction f() {\n  return \"ok\";\n}\n?>\n", "ok", codeit::kStyleString,
       "php string"},
      {"/tmp/a.php", codeit::Language::Php, "PHP",
       "<p>hi</p>\n<?php\nfunction f() {\n  return \"ok\";\n}\n?>\n", "<?php",
       codeit::kStylePreprocessor, "php open"},
      {"/tmp/a.kt", codeit::Language::Kotlin, "Kotlin", "fun main() {}\n", "fun",
       codeit::kStyleKeyword, "kt fun"},
      {"/tmp/a.swift", codeit::Language::Swift, "Swift", "func main() {}\n", "func",
       codeit::kStyleKeyword, "swift func"},
      {"/tmp/a.dart", codeit::Language::Dart, "Dart", "class Box {}\n", "class",
       codeit::kStyleKeyword, "dart class"},
      {"/tmp/a.lua", codeit::Language::Lua, "Lua", "function f()\n  return \"hi\" -- note\nend\n",
       "function", codeit::kStyleKeyword, "lua function"},
      {"/tmp/a.lua", codeit::Language::Lua, "Lua", "function f()\n  return \"hi\" -- note\nend\n",
       "note", codeit::kStyleComment, "lua note"},
      {"/tmp/a.pl", codeit::Language::Perl, "Perl", "sub run { }\n", "sub", codeit::kStyleKeyword,
       "perl sub"},
      {"/tmp/a.sh", codeit::Language::Shell, "Shell", "if true; then\n  echo \"hi\"\nfi # note\n",
       "fi", codeit::kStyleKeyword, "sh fi"},
      {"/tmp/a.sh", codeit::Language::Shell, "Shell", "if true; then\n  echo \"hi\"\nfi # note\n",
       "hi", codeit::kStyleString, "sh string"},
      {"/tmp/a.sql", codeit::Language::Sql, "SQL", "SELECT 'hi'; -- note\n", "SELECT",
       codeit::kStyleKeyword, "sql select"},
      {"/tmp/a.sql", codeit::Language::Sql, "SQL", "SELECT 'hi'; -- note\n", "hi",
       codeit::kStyleString, "sql string"},
      {"/tmp/a.sql", codeit::Language::Sql, "SQL", "SELECT 'hi'; -- note\n", "note",
       codeit::kStyleComment, "sql note"},
      {"/tmp/a.html", codeit::Language::Html, "HTML", "<body class=\"hi\">\n<!-- note -->\n",
       "body", codeit::kStyleKeyword, "html tag"},
      {"/tmp/a.html", codeit::Language::Html, "HTML", "<body class=\"hi\">\n<!-- note -->\n", "hi",
       codeit::kStyleString, "html attr"},
      {"/tmp/a.html", codeit::Language::Html, "HTML", "<body class=\"hi\">\n<!-- note -->\n",
       "note", codeit::kStyleComment, "html note"},
      {"/tmp/a.css", codeit::Language::Css, "CSS", "@media screen {}\n/* note */\n\"hi\"\n",
       "@media", codeit::kStylePreprocessor, "css media"},
      {"/tmp/a.css", codeit::Language::Css, "CSS", "@media screen {}\n/* note */\n\"hi\"\n", "note",
       codeit::kStyleComment, "css note"},
      {"/tmp/a.scss", codeit::Language::Css, "CSS", "// note\n", "// note", codeit::kStyleComment,
       "scss"},
      {"/tmp/a.json", codeit::Language::Json, "JSON", "{ \"a\": true }\n", "true",
       codeit::kStyleKeyword, "json true"},
      {"/tmp/a.json", codeit::Language::Json, "JSON", "{ \"a\": true }\n", "a",
       codeit::kStyleString, "json string"},
      {"/tmp/a.json", codeit::Language::Json, "JSON", "{ \"a\": 1 } // note\n", "// note",
       codeit::kStyleDefault, "json comment"},
      {"/tmp/a.xml", codeit::Language::Xml, "XML", "<note id=\"hi\"></note>\n", "note",
       codeit::kStyleKeyword, "xml tag"},
      {"/tmp/a.yaml", codeit::Language::Yaml, "YAML", "ok: true # note\n", "true",
       codeit::kStyleKeyword, "yaml true"},
      {"/tmp/a.yaml", codeit::Language::Yaml, "YAML", "ok: true # note\n", "note",
       codeit::kStyleComment, "yaml note"},
      {"/tmp/a.toml", codeit::Language::Toml, "TOML", "ok = true # note\n", "note",
       codeit::kStyleComment, "toml note"},
      {"/tmp/a.toml", codeit::Language::Toml, "TOML", "name = \"hi\"\n", "hi",
       codeit::kStyleString, "toml string"},
  };
  for (const auto& mark : marks) {
    const auto got = codeit::language_from_path(mark.path);
    if (got != mark.language)
      std::cerr << mark.what << " path language\n";
    CHECK(got == mark.language);
    expect_name(mark.language, mark.name);
    expect_style(mark.text, mark.language, mark.token, mark.style, mark.what);
  }

  char tmpl[] = "/tmp/code-it-m3-clips-XXXXXX";
  char* dir = mkdtemp(tmpl);
  CHECK(dir != nullptr);
  if (dir != nullptr) {
    const std::filesystem::path root(dir);
    CHECK(codeit::list_clips(root.string()).empty());
    CHECK(codeit::list_clips((root / "missing").string()).empty());
    const auto clips = root / "clips";
    std::filesystem::create_directories(clips / "skip");
    {
      std::ofstream(clips / "greet.txt") << "HOWDY";
      std::ofstream(clips / ".hidden") << "nope";
    }
    const auto listed = codeit::list_clips(clips.string());
    CHECK(listed.size() == 1);
    if (!listed.empty()) {
      CHECK(listed[0].name == "greet.txt");
      std::string body;
      CHECK(codeit::read_clip(listed[0].path, body));
      CHECK(body == "HOWDY");
    }
    std::string missing;
    CHECK(!codeit::read_clip((clips / "gone.txt").string(), missing));
    std::filesystem::remove_all(root);
  }

  return suite_test::done("m3-language");
}
