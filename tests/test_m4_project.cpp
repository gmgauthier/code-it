/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "project.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>
#include <vector>

namespace {

void expect(const std::string& got, const std::string& want, const char* what)
{
  if (got != want)
    std::cerr << what << " got [" << got << "] want [" << want << "]\n";
  CHECK(got == want);
}

void write_file(const std::filesystem::path& path, const std::string& text)
{
  std::filesystem::create_directories(path.parent_path());
  std::ofstream out(path);
  out << text;
}

bool has_node(const std::vector<codeit::ProjectNode>& nodes, const std::string& name)
{
  for (const auto& node : nodes) {
    if (node.name == name || has_node(node.children, name))
      return true;
  }
  return false;
}

const codeit::ProjectNode* child_named(const std::vector<codeit::ProjectNode>& nodes,
                                       const std::string& name)
{
  for (const auto& node : nodes) {
    if (node.name == name)
      return &node;
  }
  return nullptr;
}

}  // namespace

int main()
{
  char tmpl[] = "/tmp/code-it-m4-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);

  const auto missing = codeit::read_project_file((root / "missing.ini").string());
  CHECK(missing.build.empty());
  CHECK(missing.tools.empty());

  write_file(root / "broken.ini", "[code-it\nbuild=oops\n");
  const auto broken = codeit::read_project_file((root / "broken.ini").string());
  CHECK(broken.build.empty());
  CHECK(broken.tools.empty());

  write_file(root / "code-it.ini",
             "[code-it]\n"
             "build=make %FILE%\n"
             "build-directory=%PROJECT%\n"
             "build-pattern=([^:]+):([0-9]+)\n"
             "includes=include;../sys\n"
             "extensions=c;h\n"
             "\n"
             "[lint]\n"
             "command=echo %DIR%\n"
             "directory=%PROJECT%\n"
             "pattern=([^:]+):([0-9]+)\n"
             "\n"
             "[skipme]\n"
             "note=idle\n");
  const auto project = codeit::read_project_file((root / "code-it.ini").string());
  expect(project.build, "make %FILE%", "build");
  expect(project.build_directory, "%PROJECT%", "build-directory");
  expect(project.build_pattern, "([^:]+):([0-9]+)", "build-pattern");
  CHECK(project.includes.size() == 2);
  if (project.includes.size() == 2) {
    expect(project.includes[0], "include", "include");
    expect(project.includes[1], "../sys", "include 2");
  }
  CHECK(project.extensions.size() == 2);
  if (project.extensions.size() == 2) {
    expect(project.extensions[0], "c", "ext");
    expect(project.extensions[1], "h", "ext 2");
  }
  CHECK(project.tools.size() == 1);
  if (project.tools.size() == 1) {
    expect(project.tools[0].name, "lint", "tool");
    expect(project.tools[0].command, "echo %DIR%", "tool command");
    expect(project.tools[0].directory, "%PROJECT%", "tool directory");
    expect(project.tools[0].pattern, "([^:]+):([0-9]+)", "tool pattern");
  }

  expect(codeit::expand_tool("cc %FILE% -I%DIR% -o %PROJECT%/a.out", "/tmp/main.c", "/tmp",
                             "/work"),
         "cc /tmp/main.c -I/tmp -o /work/a.out", "expand");
  expect(codeit::expand_tool("%FILE%", "%PROJECT%", "", ""), "%PROJECT%", "expand once");

  const auto notes = codeit::notes_from_output("src/main.c:12: error\nplain\r\n", "");
  CHECK(notes.size() == 2);
  if (notes.size() == 2) {
    expect(notes[0].file, "src/main.c", "note file");
    CHECK(notes[0].line == 12);
    expect(notes[0].text, "src/main.c:12: error", "note text");
    CHECK(notes[1].file.empty());
    CHECK(notes[1].line == 0);
    expect(notes[1].text, "plain", "plain text");
  }
  const auto trailed = codeit::notes_from_output("src/main.c:12: error\n", "");
  CHECK(trailed.size() == 1);

  const auto zero = codeit::notes_from_output("main.c:0: x", "");
  CHECK(zero.size() == 1);
  if (!zero.empty()) {
    CHECK(zero[0].line == 0);
    CHECK(zero[0].file.empty());
  }

  const auto one = codeit::notes_from_output("err:12", "err:([0-9]+)");
  CHECK(one.size() == 1);
  if (!one.empty()) {
    CHECK(one[0].line == 0);
    CHECK(one[0].file.empty());
    expect(one[0].text, "err:12", "one group");
  }

  const auto bad = codeit::notes_from_output("src/main.c:12: error", "(");
  CHECK(bad.size() == 1);
  if (!bad.empty()) {
    CHECK(bad[0].file.empty());
    CHECK(bad[0].line == 0);
    expect(bad[0].text, "src/main.c:12: error", "bad pattern");
  }

  write_file(root / "main.c", "int main(void)\n{\n  return 0;\n}\n");
  write_file(root / "main.h", "extern int main(void);\n");
  write_file(root / "build.c", "int build(void) { return 1; }\n");
  write_file(root / "notes.txt", "hello\n");
  write_file(root / "Skip.C", "int skip;\n");
  write_file(root / "sub" / "other.c", "int other;\n");
  write_file(root / "docs" / "readme.txt", "docs\n");
  write_file(root / "build" / "out.c", "int out;\n");
  write_file(root / ".git" / "hidden.c", "int hidden;\n");
  std::filesystem::create_directory(root / "empty");
  std::filesystem::create_symlink("main.c", root / "alias.c");
  std::filesystem::create_symlink("sub", root / "sublink");

  const std::vector<std::string> extensions = {"c", "h"};
  const auto listed = codeit::list_project(root.string(), extensions);
  CHECK(listed.size() == 4);
  if (listed.size() == 4) {
    expect(listed[0].name, "sub", "dir first");
    CHECK(listed[0].directory);
    expect(listed[1].name, "build.c", "build.c");
    expect(listed[2].name, "main.c", "main.c");
    expect(listed[3].name, "main.h", "main.h");
  }
  const auto* sub = child_named(listed, "sub");
  CHECK(sub != nullptr);
  if (sub != nullptr) {
    CHECK(sub->children.size() == 1);
    if (sub->children.size() == 1)
      expect(sub->children[0].name, "other.c", "other.c");
  }
  CHECK(!has_node(listed, "notes.txt"));
  CHECK(!has_node(listed, "Skip.C"));
  CHECK(!has_node(listed, "readme.txt"));
  CHECK(!has_node(listed, "docs"));
  CHECK(!has_node(listed, "out.c"));
  CHECK(!has_node(listed, "hidden.c"));
  CHECK(!has_node(listed, "alias.c"));
  CHECK(!has_node(listed, "sublink"));
  CHECK(!has_node(listed, "empty"));
  CHECK(!has_node(listed, "build"));

  const auto all = codeit::list_project(root.string(), {});
  CHECK(has_node(all, "notes.txt"));
  CHECK(has_node(all, "readme.txt"));
  CHECK(has_node(all, "docs"));
  CHECK(has_node(all, "Skip.C"));
  CHECK(has_node(all, "code-it.ini"));
  CHECK(!has_node(all, "out.c"));
  CHECK(!has_node(all, "hidden.c"));
  CHECK(!has_node(all, "alias.c"));
  CHECK(!has_node(all, "sublink"));
  CHECK(!has_node(all, "empty"));

  const auto echoed = codeit::run_tool_command("/bin/echo hello-m4", root.string());
  CHECK(echoed.started);
  CHECK(echoed.status == 0);
  CHECK(echoed.output.find("hello-m4") != std::string::npos);

  const auto quoted = codeit::run_tool_command("/bin/echo \"hello m4\"", root.string());
  CHECK(quoted.started);
  CHECK(quoted.output.find("hello m4") != std::string::npos);

  const auto pwd = codeit::run_tool_command("/bin/pwd", root.string());
  CHECK(pwd.started);
  CHECK(pwd.output.find(root.filename().string()) != std::string::npos);

  const auto failed = codeit::run_tool_command("/bin/false", root.string());
  CHECK(failed.started);
  CHECK(failed.status == 1);

  const auto empty = codeit::run_tool_command("", root.string());
  CHECK(!empty.started);
  const auto unparsed = codeit::run_tool_command("/bin/echo \"", root.string());
  CHECK(!unparsed.started);
  const auto absent = codeit::run_tool_command("/no/such/code-it-tool", root.string());
  CHECK(!absent.started);

  const int result = suite_test::done("m4-project");
  std::filesystem::remove_all(root);
  return result;
}
