/* SPDX-License-Identifier: Unlicense */

#include "project.hpp"

#include <glibmm/keyfile.h>
#include <glibmm/shell.h>
#include <glibmm/spawn.h>

#include <sys/wait.h>

#include <algorithm>
#include <exception>
#include <filesystem>
#include <optional>
#include <regex>
#include <string>
#include <vector>

namespace codeit {
namespace {

const char* kGroup = "code-it";

std::string key_string(Glib::KeyFile& file, const Glib::ustring& group, const char* key)
{
  try {
    if (file.has_key(group, key))
      return file.get_string(group, key);
  } catch (const Glib::Error&) {
  }
  return {};
}

std::vector<std::string> key_list(Glib::KeyFile& file, const Glib::ustring& group, const char* key)
{
  std::vector<std::string> values;
  try {
    if (!file.has_key(group, key))
      return values;
    for (const auto& item : file.get_string_list(group, key)) {
      const std::string value = item;
      if (!value.empty())
        values.push_back(value);
    }
  } catch (const Glib::Error&) {
  }
  return values;
}

bool parse_line(const std::string& text, int& out)
{
  if (text.empty())
    return false;
  try {
    std::size_t used = 0;
    const int value = std::stoi(text, &used);
    if (used != text.size())
      return false;
    out = value;
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

std::string extension_of(const std::string& name)
{
  const auto dot = name.rfind('.');
  if (dot == std::string::npos || dot + 1 >= name.size())
    return {};
  return name.substr(dot + 1);
}

bool extension_ok(const std::string& name, const std::vector<std::string>& extensions)
{
  if (extensions.empty())
    return true;
  const std::string ext = extension_of(name);
  if (ext.empty())
    return false;
  return std::find(extensions.begin(), extensions.end(), ext) != extensions.end();
}

bool hidden_name(const std::string& name)
{
  return name.empty() || name[0] == '.';
}

void sort_nodes(std::vector<ProjectNode>& nodes)
{
  std::sort(nodes.begin(), nodes.end(), [](const ProjectNode& left, const ProjectNode& right) {
    if (left.directory != right.directory)
      return left.directory;
    return left.name < right.name;
  });
}

std::vector<ProjectNode> list_dir(const std::filesystem::path& dir,
                                  const std::vector<std::string>& extensions)
{
  std::vector<ProjectNode> nodes;
  std::error_code ec;
  std::filesystem::directory_iterator it(
      dir, std::filesystem::directory_options::skip_permission_denied, ec);
  if (ec)
    return nodes;
  const std::filesystem::directory_iterator end;
  while (it != end) {
    const std::filesystem::directory_entry entry = *it;
    it.increment(ec);
    if (ec)
      break;
    const std::string name = entry.path().filename().string();
    if (hidden_name(name))
      continue;
    std::error_code kind;
    if (entry.is_symlink(kind))
      continue;
    if (entry.is_directory(kind)) {
      if (name == "build")
        continue;
      auto children = list_dir(entry.path(), extensions);
      if (children.empty())
        continue;
      ProjectNode node;
      node.name = name;
      node.path = entry.path().string();
      node.directory = true;
      node.children = std::move(children);
      nodes.push_back(std::move(node));
      continue;
    }
    if (!entry.is_regular_file(kind))
      continue;
    if (!extension_ok(name, extensions))
      continue;
    ProjectNode node;
    node.name = name;
    node.path = entry.path().string();
    nodes.push_back(std::move(node));
  }
  sort_nodes(nodes);
  return nodes;
}

void push_note(std::vector<ToolNote>& notes, const std::string& text,
               const std::optional<std::regex>& pattern)
{
  ToolNote note;
  note.text = text;
  if (pattern) {
    std::smatch match;
    if (std::regex_search(text, match, *pattern) && match.size() >= 3) {
      int line = 0;
      const std::string file = match[1].str();
      if (!file.empty() && parse_line(match[2].str(), line) && line >= 1) {
        note.file = file;
        note.line = line;
      }
    }
  }
  notes.push_back(std::move(note));
}

}  // namespace

ProjectFile read_project_file(const std::string& path)
{
  ProjectFile project;
  if (path.empty())
    return project;
  Glib::KeyFile file;
  try {
    if (!file.load_from_file(path))
      return project;
  } catch (const Glib::Error&) {
    return project;
  }

  if (file.has_group(kGroup)) {
    project.build = key_string(file, kGroup, "build");
    project.build_directory = key_string(file, kGroup, "build-directory");
    project.build_pattern = key_string(file, kGroup, "build-pattern");
    project.includes = key_list(file, kGroup, "includes");
    project.extensions = key_list(file, kGroup, "extensions");
  }

  try {
    for (const auto& group : file.get_groups()) {
      const std::string name = group;
      if (name == kGroup)
        continue;
      const std::string command = key_string(file, group, "command");
      if (command.empty())
        continue;
      Tool tool;
      tool.name = name;
      tool.command = command;
      tool.directory = key_string(file, group, "directory");
      tool.pattern = key_string(file, group, "pattern");
      project.tools.push_back(std::move(tool));
    }
  } catch (const Glib::Error&) {
  }
  return project;
}

std::string expand_tool(const std::string& text, const std::string& file, const std::string& dir,
                        const std::string& project)
{
  std::string out;
  out.reserve(text.size());
  for (std::size_t i = 0; i < text.size();) {
    if (text.compare(i, 9, "%PROJECT%") == 0) {
      out += project;
      i += 9;
    } else if (text.compare(i, 6, "%FILE%") == 0) {
      out += file;
      i += 6;
    } else if (text.compare(i, 5, "%DIR%") == 0) {
      out += dir;
      i += 5;
    } else {
      out += text[i];
      ++i;
    }
  }
  return out;
}

std::vector<ToolNote> notes_from_output(const std::string& output, const std::string& pattern)
{
  std::vector<ToolNote> notes;
  const std::string used = pattern.empty() ? std::string(kToolPattern) : pattern;
  std::optional<std::regex> compiled;
  try {
    compiled.emplace(used, std::regex::ECMAScript);
  } catch (const std::exception&) {
  }

  std::size_t start = 0;
  for (std::size_t i = 0; i < output.size();) {
    if (output[i] != '\n' && output[i] != '\r') {
      ++i;
      continue;
    }
    push_note(notes, output.substr(start, i - start), compiled);
    if (output[i] == '\r' && i + 1 < output.size() && output[i + 1] == '\n')
      i += 2;
    else
      ++i;
    start = i;
  }
  if (start < output.size())
    push_note(notes, output.substr(start), compiled);
  return notes;
}

std::vector<ProjectNode> list_project(const std::string& root,
                                      const std::vector<std::string>& extensions)
{
  if (root.empty())
    return {};
  const std::filesystem::path path(root);
  std::error_code ec;
  if (!std::filesystem::is_directory(path, ec))
    return {};
  return list_dir(path, extensions);
}

ToolResult run_tool_command(const std::string& command, const std::string& directory)
{
  ToolResult result;
  if (command.empty())
    return result;
  std::vector<std::string> argv;
  try {
    argv = Glib::shell_parse_argv(command);
  } catch (const Glib::Error&) {
    return result;
  }
  if (argv.empty())
    return result;

  std::string out;
  std::string err;
  int status = 0;
  try {
    Glib::spawn_sync(directory, argv, Glib::SPAWN_SEARCH_PATH, Glib::SlotSpawnChildSetup(), &out,
                     &err, &status);
  } catch (const Glib::Error&) {
    return result;
  }
  result.started = true;
  if (WIFEXITED(status))
    result.status = WEXITSTATUS(status);
  else
    result.status = status;
  result.output = out + err;
  return result;
}

}  // namespace codeit
