/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "find_files.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>

namespace {

std::filesystem::path make_temp()
{
  char tmpl[] = "/tmp/code-it-find-XXXXXX";
  char* dir = mkdtemp(tmpl);
  CHECK(dir != nullptr);
  return dir == nullptr ? std::filesystem::path() : std::filesystem::path(dir);
}

void write_file(const std::filesystem::path& path, const std::string& bytes)
{
  std::filesystem::create_directories(path.parent_path());
  std::ofstream out(path, std::ios::binary);
  out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  CHECK(static_cast<bool>(out));
}

bool has_path(const codeit::FindStats& stats, const std::filesystem::path& path)
{
  for (const auto& hit : stats.hits) {
    if (hit.path == path.string())
      return true;
  }
  return false;
}

}  // namespace

int main()
{
  const std::filesystem::path root = make_temp();
  if (root.empty())
    return 1;

  const auto a = root / "two" / "a.txt";
  const auto b = root / "two" / "b.txt";
  write_file(a, "alpha\n");
  write_file(b, "beta\nalpha\n");
  const codeit::FindStats both = codeit::find_in_files((root / "two").string(), "alpha", true);
  CHECK(both.hits.size() == 2);
  CHECK(!both.capped);
  CHECK(has_path(both, a));
  CHECK(has_path(both, b));
  for (const auto& hit : both.hits) {
    if (hit.path == b.string()) {
      CHECK(hit.line == 2);
      CHECK(hit.text == "alpha");
    }
  }

  write_file(root / "case" / "word.txt", "Hello\n");
  const auto case_dir = (root / "case").string();
  CHECK(codeit::find_in_files(case_dir, "hello", false).hits.size() == 1);
  CHECK(codeit::find_in_files(case_dir, "hello", true).hits.empty());

  write_file(root / "skip" / "keep.txt", "hidden\n");
  write_file(root / "skip" / "build.txt", "hidden\n");
  write_file(root / "skip" / ".git" / "secret.txt", "hidden\n");
  write_file(root / "skip" / "build" / "out.txt", "hidden\n");
  write_file(root / "skip" / ".cache" / "x.txt", "hidden\n");
  write_file(root / "outside.txt", "hidden\n");
  std::filesystem::create_symlink(root / "outside.txt", root / "skip" / "link.txt");
  const codeit::FindStats skipped = codeit::find_in_files((root / "skip").string(), "hidden", true);
  CHECK(skipped.hits.size() == 2);
  for (const auto& hit : skipped.hits) {
    CHECK(hit.path.find("/.git/") == std::string::npos);
    CHECK(hit.path.find("/build/") == std::string::npos);
    CHECK(hit.path.find("/.cache/") == std::string::npos);
    CHECK(hit.path.find("link.txt") == std::string::npos);
  }

  write_file(root / "eol" / "crlf.txt", "red\r\nblue\r\n");
  write_file(root / "eol" / "cr.txt", "red\rblue\r");
  const codeit::FindStats crlf = codeit::find_in_files((root / "eol" / "crlf.txt").string(), "blue", true);
  CHECK(crlf.hits.size() == 1);
  CHECK(crlf.hits[0].line == 2);
  CHECK(crlf.hits[0].text == "blue");
  const codeit::FindStats cr = codeit::find_in_files((root / "eol" / "cr.txt").string(), "blue", true);
  CHECK(cr.hits.size() == 1);
  CHECK(cr.hits[0].line == 2);
  CHECK(cr.hits[0].text == "blue");

  write_file(root / "bin" / "nul.txt", std::string("hit\0more", 8));
  CHECK(codeit::find_in_files((root / "bin").string(), "hit", true).hits.empty());

  write_file(root / "cap" / "a.txt", "needle\n");
  write_file(root / "cap" / "b.txt", "needle\n");
  write_file(root / "cap" / "c.txt", "needle\n");
  const codeit::FindStats capped = codeit::find_in_files((root / "cap").string(), "needle", true, 2);
  CHECK(capped.hits.size() == 2);
  CHECK(capped.capped);

  CHECK(codeit::find_in_files((root / "cap").string(), "", true).hits.empty());
  CHECK(!codeit::find_in_files((root / "cap").string(), "", true).capped);

  write_file(root / "nest" / "sub" / "inner.txt", "deep\n");
  const codeit::FindStats nested = codeit::find_in_files((root / "nest").string(), "deep", true);
  CHECK(nested.hits.size() == 1);
  CHECK(nested.hits[0].line == 1);
  CHECK(nested.hits[0].path == (root / "nest" / "sub" / "inner.txt").string());

  write_file(root / "span" / "lines.txt", "a\nb\n");
  CHECK(codeit::find_in_files((root / "span").string(), "a\nb", true).hits.empty());

  std::string big(1024 * 1024 + 1, 'x');
  big.replace(0, 6, "needle");
  write_file(root / "huge" / "big.txt", big);
  write_file(root / "huge" / "small.txt", "needle\n");
  const codeit::FindStats huge = codeit::find_in_files((root / "huge").string(), "needle", true);
  CHECK(huge.hits.size() == 1);
  CHECK(huge.hits[0].path == (root / "huge" / "small.txt").string());

  CHECK(codeit::find_in_files((root / "missing").string(), "needle", true).hits.empty());

  std::filesystem::remove_all(root);
  return suite_test::done("m2-find-files");
}
