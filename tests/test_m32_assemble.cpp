/* SPDX-License-Identifier: Unlicense */

#include "assemble.hpp"
#include "check.hpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

void expect_plan(codeit::AssembleFormat format, const std::string& source,
                 const std::vector<std::string>& argv, const std::string& directory,
                 const std::string& output, const char* what)
{
  codeit::AssembleCommand command;
  const bool ok = codeit::plan_assemble(format, source, command);
  if (!ok)
    std::cerr << what << " rejected\n";
  CHECK(ok);
  if (command.argv != argv)
    std::cerr << what << " argv\n";
  CHECK(command.argv == argv);
  CHECK(command.directory == directory);
  CHECK(command.output == output);
}

}  // namespace

int main()
{
  codeit::AssembleCommand rejected;
  CHECK(!codeit::plan_assemble(codeit::AssembleFormat::Tos, "", rejected));

  expect_plan(codeit::AssembleFormat::Tos, "/tmp/work/hello.s68",
              {"vasmm68k_mot", "-Ftos", "-o", "/tmp/work/hello.tos", "/tmp/work/hello.s68"},
              "/tmp/work", "/tmp/work/hello.tos", "tos");
  expect_plan(codeit::AssembleFormat::Hunk, "/tmp/work/hello.s68",
              {"vasmm68k_mot", "-Fhunk", "-o", "/tmp/work/hello.o", "/tmp/work/hello.s68"},
              "/tmp/work", "/tmp/work/hello.o", "hunk");
  expect_plan(codeit::AssembleFormat::Tos, "hello.s68",
              {"vasmm68k_mot", "-Ftos", "-o", "hello.tos", "hello.s68"}, ".", "hello.tos",
              "relative");

  return suite_test::done("m32-assemble");
}
