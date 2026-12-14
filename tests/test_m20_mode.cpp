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
  const std::string disk = std::string("10 PRINT") + "\x9b" + "20 GOTO 10" + "\x9b";
  const codeit::TextFile file = codeit::TextFile::from_bytes(disk);
  CHECK(file.encoding == codeit::Encoding::Atascii);
  CHECK(file.ending == codeit::LineEnding::Atari);
  CHECK(file.text == "10 PRINT\n20 GOTO 10\n");
  CHECK(bytes_of(file) == disk);

  const std::string graphic = std::string("A") + "\xE0" + "\x9b";
  const codeit::TextFile drawn = codeit::TextFile::from_bytes(graphic);
  CHECK(drawn.encoding == codeit::Encoding::Atascii);
  CHECK(drawn.ending == codeit::LineEnding::Atari);
  CHECK(drawn.text == std::string("A") + "\xC3\xA0" + "\n");
  CHECK(bytes_of(drawn) == graphic);

  codeit::TextFile breaks;
  breaks.encoding = codeit::Encoding::Atascii;
  breaks.ending = codeit::LineEnding::Atari;
  breaks.text = "a\r\nb\n";
  CHECK(bytes_of(breaks) == std::string("a") + "\x9b" + "b" + "\x9b");

  const std::string snow = std::string("\xC5\x9B") + "\n";
  const codeit::TextFile utf8 = codeit::TextFile::from_bytes(snow);
  CHECK(utf8.encoding == codeit::Encoding::Utf8);
  CHECK(utf8.ending == codeit::LineEnding::Lf);
  CHECK(utf8.text == snow);
  CHECK(bytes_of(utf8) == snow);

  const std::string mixed = std::string("a") + "\x9b" + "\n";
  const codeit::TextFile latin = codeit::TextFile::from_bytes(mixed);
  CHECK(latin.encoding == codeit::Encoding::Latin1);
  CHECK(latin.ending == codeit::LineEnding::Lf);

  const codeit::TextFile ascii = codeit::TextFile::from_bytes("hello\n");
  CHECK(ascii.encoding == codeit::Encoding::Utf8);
  CHECK(ascii.ending == codeit::LineEnding::Lf);

  codeit::TextFile euro;
  euro.encoding = codeit::Encoding::Atascii;
  euro.text = "\xE2\x82\xAC";
  std::string kept = "keep";
  CHECK(!euro.to_bytes(kept));
  CHECK(kept == "keep");

  codeit::TextFile blank;
  blank.encoding = codeit::Encoding::Atascii;
  blank.ending = codeit::LineEnding::Atari;
  CHECK(bytes_of(blank).empty());

  return suite_test::done("m20-mode");
}
