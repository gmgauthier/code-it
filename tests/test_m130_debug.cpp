/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "debug.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

void expect_plan(const std::string& source, const std::vector<std::string>& argv,
                 const std::string& directory, const char* what)
{
  codeit::DebugCommand command;
  const bool ok = codeit::plan_debug(source, command);
  if (!ok)
    std::cerr << what << " rejected\n";
  CHECK(ok);
  if (command.argv != argv)
    std::cerr << what << " argv\n";
  CHECK(command.argv == argv);
  CHECK(command.directory == directory);
  for (const auto& arg : command.argv) {
    CHECK(arg != "--remote");
    CHECK(arg != "remote");
    CHECK(arg.find("gdbserver") == std::string::npos);
    CHECK(arg.find(':') == std::string::npos);
  }
}

}  // namespace

int main()
{
  codeit::DebugCommand rejected;
  CHECK(!codeit::plan_debug("", rejected));
  CHECK(!codeit::plan_debug("/tmp/work/", rejected));

  expect_plan("/tmp/work/debug.c", {"gdb", "-batch", "-ex", "quit", "/tmp/work/debug.c"},
              "/tmp/work", "absolute");
  expect_plan("debug.c", {"gdb", "-batch", "-ex", "quit", "debug.c"}, ".", "relative");

  return suite_test::done("m130-debug");
}
