/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "text_file.hpp"

#include <string>

namespace {

std::string bytes_of(codeit::TextFile file)
{
  std::string out = "unchanged";
  if (!file.to_bytes(out))
    return {};
  return out;
}

}  // namespace

int main()
{
  const codeit::TextFile utf8 = codeit::TextFile::from_bytes("hello\nworld\n");
  CHECK(utf8.encoding == codeit::Encoding::Utf8);
  CHECK(utf8.ending == codeit::LineEnding::Lf);
  CHECK(!utf8.bom);
  CHECK(utf8.text == "hello\nworld\n");
  CHECK(bytes_of(utf8) == "hello\nworld\n");

  const std::string latin1 = std::string("caf") + "\xE9" + "\r\n";
  const codeit::TextFile latin = codeit::TextFile::from_bytes(latin1);
  CHECK(latin.encoding == codeit::Encoding::Latin1);
  CHECK(latin.ending == codeit::LineEnding::Crlf);
  CHECK(!latin.bom);
  CHECK(latin.text == std::string("caf") + "\xC3\xA9" + "\r\n");
  CHECK(bytes_of(latin) == latin1);

  const std::string utf8_e = std::string("caf") + "\xC3\xA9" + "\n";
  const codeit::TextFile accent = codeit::TextFile::from_bytes(utf8_e);
  CHECK(accent.encoding == codeit::Encoding::Utf8);
  CHECK(accent.ending == codeit::LineEnding::Lf);
  CHECK(bytes_of(accent) == utf8_e);

  const codeit::TextFile cr = codeit::TextFile::from_bytes("a\rb\r");
  CHECK(cr.ending == codeit::LineEnding::Cr);
  CHECK(cr.text == "a\rb\r");
  CHECK(bytes_of(cr) == "a\rb\r");

  const std::string bombed = std::string("\xEF\xBB\xBF") + "hello\n";
  const codeit::TextFile bom = codeit::TextFile::from_bytes(bombed);
  CHECK(bom.bom);
  CHECK(bom.encoding == codeit::Encoding::Utf8);
  CHECK(bom.ending == codeit::LineEnding::Lf);
  CHECK(bom.text == "hello\n");
  CHECK(bytes_of(bom) == bombed);

  const std::string mixed = "a\r\nb\nc\r";
  const codeit::TextFile mix = codeit::TextFile::from_bytes(mixed);
  CHECK(mix.ending == codeit::LineEnding::Crlf);
  CHECK(mix.text == mixed);
  CHECK(bytes_of(mix) == mixed);

  const codeit::TextFile tied = codeit::TextFile::from_bytes("a\r\nb\n");
  CHECK(tied.ending == codeit::LineEnding::Crlf);
  CHECK(tied.text == "a\r\nb\n");

  const codeit::TextFile lf_over = codeit::TextFile::from_bytes("a\nb\nc\r\n");
  CHECK(lf_over.ending == codeit::LineEnding::Lf);
  CHECK(bytes_of(lf_over) == "a\nb\nc\r\n");

  const codeit::TextFile empty = codeit::TextFile::from_bytes("");
  CHECK(empty.encoding == codeit::Encoding::Utf8);
  CHECK(empty.ending == codeit::LineEnding::Lf);
  CHECK(!empty.bom);
  CHECK(empty.text.empty());
  CHECK(bytes_of(empty).empty());

  codeit::TextFile euro;
  euro.encoding = codeit::Encoding::Latin1;
  euro.text = "\xE2\x82\xAC";
  std::string kept = "keep";
  CHECK(!euro.to_bytes(kept));
  CHECK(kept == "keep");

  return suite_test::done("m1-text-file");
}
