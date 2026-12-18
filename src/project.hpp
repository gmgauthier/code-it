/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace codeit {

/* A missing or broken code-it.ini yields an empty project.
 * The code-it group holds the build line. Any other group with a command is a tool.
 * %FILE%, %DIR%, and %PROJECT% expand once, and a value that appears by substitution
 * is left as text. Notes take group 1 as the file and group 2 as the line.
 * list_project skips names that start with '.', a directory named build, and symlinks.
 * A directory is listed only when it contains a listed file. */

inline constexpr const char* kToolPattern = "([^:\\n]+):([0-9]+)";

struct Tool {
  std::string name;
  std::string command;
  std::string directory;
  std::string pattern;
};

struct ProjectFile {
  std::string build;
  std::string build_directory;
  std::string build_pattern;
  std::vector<std::string> includes;
  std::vector<std::string> extensions;
  std::vector<Tool> tools;
};

struct ProjectNode {
  std::string name;
  std::string path;
  bool directory = false;
  std::vector<ProjectNode> children;
};

struct ToolNote {
  std::string file;
  int line = 0;
  std::string text;
};

struct ToolResult {
  bool started = false;
  int status = 0;
  std::string output;
  std::string stdout_text;
};

ProjectFile read_project_file(const std::string& path);
std::string expand_tool(const std::string& text, const std::string& file, const std::string& dir,
                        const std::string& project);
std::vector<ToolNote> notes_from_output(const std::string& output, const std::string& pattern);
std::vector<ProjectNode> list_project(const std::string& root,
                                      const std::vector<std::string>& extensions);
ToolResult run_tool_command(const std::string& command, const std::string& directory);

}  // namespace codeit
