/* SPDX-License-Identifier: Unlicense */

#include "assemble.hpp"
#include "check.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

void expect_plan(const std::string& source, const std::vector<std::string>& argv,
                 const std::string& directory, const std::string& output, const char* what)
{
  codeit::AssembleCommand command;
  const bool ok = codeit::plan_assemble(codeit::AssembleFormat::Effectus, source, command);
  if (!ok)
    std::cerr << what << " rejected\n";
  CHECK(ok);
  if (command.argv != argv)
    std::cerr << what << " argv\n";
  CHECK(command.argv == argv);
  CHECK(command.directory == directory);
  CHECK(command.output == output);
  CHECK(command.macbinary.empty());
  CHECK(command.image.empty());
}

}  // namespace

int main()
{
  codeit::AssembleCommand rejected;
  CHECK(!codeit::plan_assemble(codeit::AssembleFormat::Effectus, "", rejected));

  expect_plan("/tmp/work/hello.act", {"effectus", "/tmp/work/hello.act", "-o:xex", "-target:a8"},
              "/tmp/work", "/tmp/work/hello.xex", "act");
  expect_plan("/tmp/work/hello.action",
              {"effectus", "/tmp/work/hello.action", "-o:xex", "-target:a8"}, "/tmp/work",
              "/tmp/work/hello.xex", "action");
  expect_plan("hello.act", {"effectus", "hello.act", "-o:xex", "-target:a8"}, ".", "hello.xex",
              "relative");

  return suite_test::done("m80-assemble");
}
