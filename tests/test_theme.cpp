/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "theme.hpp"

#include <string>
#include <vector>

namespace {

int luma(int colour)
{
  const int red = colour & 0xFF;
  const int green = (colour >> 8) & 0xFF;
  const int blue = (colour >> 16) & 0xFF;
  return red * 3 + green * 6 + blue;
}

bool in_range(int colour)
{
  return colour >= 0 && colour <= 0xFFFFFF;
}

}  // namespace

int main()
{
  const auto& table = codeit::themes();
  CHECK(table.size() == 8);
  CHECK(std::string(table[0].name) == "Paper");
  CHECK(table[0].chrome_gutter);
  CHECK(table[0].plain_selection);
  CHECK(table[0].paper == 0xFFFFFF);
  CHECK(table[0].ink == 0x000000);
  CHECK(table[0].comment == 0x008000);
  CHECK(table[0].string == 0x1515A3);
  CHECK(table[0].keyword == 0x800000);
  CHECK(table[0].number == 0x008080);
  CHECK(table[0].preprocessor == 0x800080);
  CHECK(table[0].heading == 0x000080);
  CHECK(table[0].code == 0x404040);
  CHECK(table[0].caret == 0x000000);
  CHECK(table[0].edge == 0xC0C0C0);
  CHECK(table[0].bookmark == 0xC06020);
  CHECK(table[0].minimap_fore == 0x404040);
  CHECK(table[0].minimap_back == 0xE0E0E0);

  const char* names[] = {"Paper", "Warm",  "Draft",    "Green bar",
                         "Ink",   "Night", "Phosphor", "Amber"};
  const char* labels[] = {"_Paper", "_Warm",  "_Draft",    "_Green bar",
                          "_Ink",   "_Night", "P_hosphor", "_Amber"};
  std::vector<std::string> seen_name;
  std::vector<int> seen_paper;
  std::vector<char> seen_key;
  for (std::size_t i = 0; i < table.size(); ++i) {
    const codeit::Theme& theme = table[i];
    CHECK(std::string(theme.name) == names[i]);
    CHECK(std::string(theme.label) == labels[i]);
    CHECK(in_range(theme.paper));
    CHECK(in_range(theme.ink));
    CHECK(in_range(theme.comment));
    CHECK(in_range(theme.string));
    CHECK(in_range(theme.keyword));
    CHECK(in_range(theme.number));
    CHECK(in_range(theme.preprocessor));
    CHECK(in_range(theme.heading));
    CHECK(in_range(theme.code));
    CHECK(in_range(theme.caret));
    CHECK(in_range(theme.selection));
    CHECK(in_range(theme.gutter));
    CHECK(in_range(theme.line_fore));
    CHECK(in_range(theme.edge));
    CHECK(in_range(theme.bookmark));
    CHECK(in_range(theme.minimap_fore));
    CHECK(in_range(theme.minimap_back));
    CHECK(in_range(theme.brace_back));
    const bool light = i < 4;
    CHECK(theme.chrome_gutter == (i == 0));
    CHECK(theme.plain_selection == (i == 0));
    if (light)
      CHECK(luma(theme.paper) > luma(theme.ink));
    else
      CHECK(luma(theme.paper) < luma(theme.ink));
    if (!theme.chrome_gutter)
      CHECK(luma(theme.gutter) < luma(theme.paper));
    CHECK(codeit::known_theme_name(theme.name));
    CHECK(std::string(codeit::theme_named(theme.name).name) == theme.name);
    for (const auto& prior : seen_name)
      CHECK(prior != theme.name);
    for (int prior : seen_paper)
      CHECK(prior != theme.paper);
    const std::string label = theme.label;
    const auto mark = label.find('_');
    CHECK(mark != std::string::npos);
    CHECK(mark + 1 < label.size());
    char key = label[mark + 1];
    if (key >= 'A' && key <= 'Z')
      key = static_cast<char>(key - 'A' + 'a');
    for (char prior : seen_key)
      CHECK(prior != key);
    seen_name.emplace_back(theme.name);
    seen_paper.push_back(theme.paper);
    seen_key.push_back(key);
  }

  CHECK(std::string(codeit::theme_named("").name) == "Paper");
  CHECK(std::string(codeit::theme_named("nope").name) == "Paper");
  CHECK(!codeit::known_theme_name(""));
  CHECK(!codeit::known_theme_name("nope"));
  CHECK(!codeit::known_theme_name("night"));
  CHECK(codeit::theme_named("Night").paper == 0x181210);
  CHECK(codeit::theme_named("Night").ink == 0xD6CEC8);
  CHECK(codeit::theme_named("Phosphor").paper == 0x000800);
  CHECK(codeit::theme_named("Phosphor").ink == 0x8CE68C);
  CHECK(codeit::theme_named("Amber").ink == 0x28B0FF);
  CHECK(codeit::theme_named("Ink").gutter == 0x1E1A18);
  CHECK(codeit::theme_named("Green bar").paper == 0xE2F2E6);

  return suite_test::done("theme");
}
