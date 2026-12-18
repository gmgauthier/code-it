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
  const std::string petscii_bytes("\xC1\x42\x0D", 3);
  const codeit::TextFile petscii = codeit::TextFile::from_bytes(petscii_bytes);
  CHECK(petscii.encoding == codeit::Encoding::Petscii);
  CHECK(petscii.ending == codeit::LineEnding::Petscii);
  CHECK(petscii.text == "Ab\n");
  CHECK(bytes_of(petscii) == petscii_bytes);

  const codeit::TextFile ascii_cr = codeit::TextFile::from_bytes("Ab\r");
  CHECK(ascii_cr.encoding == codeit::Encoding::Utf8);
  CHECK(ascii_cr.ending == codeit::LineEnding::Cr);
  CHECK(ascii_cr.text == "Ab\r");

  const std::string apple_bytes("\xC8\xE9\x8D", 3);
  const codeit::TextFile apple = codeit::TextFile::from_bytes(apple_bytes);
  CHECK(apple.encoding == codeit::Encoding::Apple);
  CHECK(apple.ending == codeit::LineEnding::Apple);
  CHECK(apple.text == "Hi\n");
  CHECK(bytes_of(apple) == apple_bytes);

  const std::string atascii_bytes = std::string("10 PRINT") + "\x9B";
  const codeit::TextFile atascii = codeit::TextFile::from_bytes(atascii_bytes);
  CHECK(atascii.encoding == codeit::Encoding::Atascii);
  CHECK(atascii.ending == codeit::LineEnding::Atari);
  CHECK(atascii.text == "10 PRINT\n");

  const std::string latin1 = std::string("caf") + "\xE9" + "\r\n";
  const codeit::TextFile latin = codeit::TextFile::from_bytes(latin1);
  CHECK(latin.encoding == codeit::Encoding::Latin1);

  codeit::TextFile euro;
  euro.encoding = codeit::Encoding::Petscii;
  euro.text = "\xE2\x82\xAC";
  std::string kept = "keep";
  CHECK(!euro.to_bytes(kept));
  CHECK(kept == "keep");

  codeit::TextFile tab;
  tab.encoding = codeit::Encoding::Apple;
  tab.text = "\t";
  CHECK(!tab.to_bytes(kept));
  CHECK(kept == "keep");

  return suite_test::done("m60-text");
}
