/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <array>
#include <string_view>

namespace codeit {

/* Editor colours are Scintilla's 0xBBGGRR. Paper matches the colours set up
 * with the editor, including the gray gutter Scintilla paints itself. */

struct Theme {
  const char* name = "";
  const char* label = "";
  bool chrome_gutter = false;
  bool plain_selection = false;
  int paper = 0xFFFFFF;
  int ink = 0;
  int comment = 0x008000;
  int string = 0x1515A3;
  int keyword = 0x800000;
  int number = 0x008080;
  int preprocessor = 0x800080;
  int heading = 0x000080;
  int code = 0x404040;
  int caret = 0;
  int selection = 0xC0C0C0;
  int gutter = 0xE0E0E0;
  int line_fore = 0x404040;
  int edge = 0xC0C0C0;
  int bookmark = 0xC06020;
  int minimap_fore = 0x404040;
  int minimap_back = 0xE0E0E0;
  int brace_back = 0xE0E0E0;
};

inline Theme make_paper()
{
  Theme theme;
  theme.name = "Paper";
  theme.label = "_Paper";
  theme.chrome_gutter = true;
  theme.plain_selection = true;
  theme.paper = 0xFFFFFF;
  theme.ink = 0x000000;
  theme.comment = 0x008000;
  theme.string = 0x1515A3;
  theme.keyword = 0x800000;
  theme.number = 0x008080;
  theme.preprocessor = 0x800080;
  theme.heading = 0x000080;
  theme.code = 0x404040;
  theme.caret = 0x000000;
  theme.selection = 0xC0C0C0;
  theme.gutter = 0xE0E0E0;
  theme.line_fore = 0x000000;
  theme.edge = 0xC0C0C0;
  theme.bookmark = 0xC06020;
  theme.minimap_fore = 0x404040;
  theme.minimap_back = 0xE0E0E0;
  theme.brace_back = 0xFFFFFF;
  return theme;
}

inline Theme make_warm()
{
  Theme theme;
  theme.name = "Warm";
  theme.label = "_Warm";
  theme.paper = 0xE6F0F4;
  theme.ink = 0x182028;
  theme.comment = 0x286428;
  theme.string = 0x14328C;
  theme.keyword = 0x142878;
  theme.number = 0x5A5A14;
  theme.preprocessor = 0x5A286E;
  theme.heading = 0x6E3228;
  theme.code = 0x323C46;
  theme.caret = 0x182028;
  theme.selection = 0x96BED2;
  theme.gutter = 0xD0DEE4;
  theme.line_fore = 0x3C4C58;
  theme.edge = 0xA0B4BE;
  theme.bookmark = 0x1E5AB4;
  theme.minimap_fore = 0x3C4650;
  theme.minimap_back = 0xD0DEE4;
  theme.brace_back = 0xD0E2EC;
  return theme;
}

inline Theme make_draft()
{
  Theme theme;
  theme.name = "Draft";
  theme.label = "_Draft";
  theme.paper = 0xE8ECEC;
  theme.ink = 0x1E1E1E;
  theme.comment = 0x3C6E3C;
  theme.string = 0x282896;
  theme.keyword = 0x823214;
  theme.number = 0x6E6414;
  theme.preprocessor = 0x6E326E;
  theme.heading = 0x643C14;
  theme.code = 0x464646;
  theme.caret = 0x1E1E1E;
  theme.selection = 0xDCCDBE;
  theme.gutter = 0xD8DCDC;
  theme.line_fore = 0x4E4E4E;
  theme.edge = 0xB0B4B4;
  theme.bookmark = 0x3264C8;
  theme.minimap_fore = 0x464646;
  theme.minimap_back = 0xD8DCDC;
  theme.brace_back = 0xD4D8D8;
  return theme;
}

inline Theme make_green_bar()
{
  Theme theme;
  theme.name = "Green bar";
  theme.label = "_Green bar";
  theme.paper = 0xE2F2E6;
  theme.ink = 0x182814;
  theme.comment = 0x285A1E;
  theme.string = 0x143C8C;
  theme.keyword = 0x1E4614;
  theme.number = 0x505014;
  theme.preprocessor = 0x643246;
  theme.heading = 0x5A460A;
  theme.code = 0x284628;
  theme.caret = 0x182814;
  theme.selection = 0xAAD2B4;
  theme.gutter = 0xCEE4D2;
  theme.line_fore = 0x2C4630;
  theme.edge = 0x90B898;
  theme.bookmark = 0x1E7038;
  theme.minimap_fore = 0x284628;
  theme.minimap_back = 0xCEE4D2;
  theme.brace_back = 0xC6E4CC;
  return theme;
}

inline Theme make_ink()
{
  Theme theme;
  theme.name = "Ink";
  theme.label = "_Ink";
  theme.paper = 0x262220;
  theme.ink = 0xD8DCDC;
  theme.comment = 0x6EA078;
  theme.string = 0x78A0D2;
  theme.keyword = 0xE6B48C;
  theme.number = 0xB4C88C;
  theme.preprocessor = 0xBE8CBE;
  theme.heading = 0xE6BEA0;
  theme.code = 0xAAAAAA;
  theme.caret = 0xDCE6E6;
  theme.selection = 0x5A463C;
  theme.gutter = 0x1E1A18;
  theme.line_fore = 0x96908C;
  theme.edge = 0x46403C;
  theme.bookmark = 0x3C8CDC;
  theme.minimap_fore = 0xAAA4A0;
  theme.minimap_back = 0x1E1A18;
  theme.brace_back = 0x5A463C;
  return theme;
}

inline Theme make_night()
{
  Theme theme;
  theme.name = "Night";
  theme.label = "_Night";
  theme.paper = 0x181210;
  theme.ink = 0xD6CEC8;
  theme.comment = 0x648C64;
  theme.string = 0x6E96C8;
  theme.keyword = 0xDCAA82;
  theme.number = 0xAABE78;
  theme.preprocessor = 0xB482B4;
  theme.heading = 0xDCB496;
  theme.code = 0xA49C96;
  theme.caret = 0xE6E0DC;
  theme.selection = 0x463228;
  theme.gutter = 0x120E0C;
  theme.line_fore = 0x82766E;
  theme.edge = 0x382E28;
  theme.bookmark = 0x4696E6;
  theme.minimap_fore = 0xA0948C;
  theme.minimap_back = 0x120E0C;
  theme.brace_back = 0x463228;
  return theme;
}

inline Theme make_phosphor()
{
  Theme theme;
  theme.name = "Phosphor";
  theme.label = "P_hosphor";
  theme.paper = 0x000800;
  theme.ink = 0x8CE68C;
  theme.comment = 0x468C46;
  theme.string = 0x78E6B4;
  theme.keyword = 0xB4FFB4;
  theme.number = 0xA0C878;
  theme.preprocessor = 0x64B464;
  theme.heading = 0xB4FFC8;
  theme.code = 0x64AA64;
  theme.caret = 0xB4FFB4;
  theme.selection = 0x003200;
  theme.gutter = 0x000400;
  theme.line_fore = 0x3C783C;
  theme.edge = 0x003C00;
  theme.bookmark = 0x50DCC8;
  theme.minimap_fore = 0x50A050;
  theme.minimap_back = 0x000400;
  theme.brace_back = 0x004000;
  return theme;
}

inline Theme make_amber()
{
  Theme theme;
  theme.name = "Amber";
  theme.label = "_Amber";
  theme.paper = 0x000608;
  theme.ink = 0x28B0FF;
  theme.comment = 0x1478B4;
  theme.string = 0x50C8FF;
  theme.keyword = 0x64D2FF;
  theme.number = 0x32A0DC;
  theme.preprocessor = 0x288CC8;
  theme.heading = 0x78DCFF;
  theme.code = 0x288CBE;
  theme.caret = 0x50C8FF;
  theme.selection = 0x001E32;
  theme.gutter = 0x000304;
  theme.line_fore = 0x145A8C;
  theme.edge = 0x00283C;
  theme.bookmark = 0x148CFF;
  theme.minimap_fore = 0x1E6EA0;
  theme.minimap_back = 0x000304;
  theme.brace_back = 0x00283C;
  return theme;
}

inline const std::array<Theme, 8>& themes()
{
  static const std::array<Theme, 8> table = {
      make_paper(), make_warm(),  make_draft(),    make_green_bar(),
      make_ink(),   make_night(), make_phosphor(), make_amber(),
  };
  return table;
}

inline const Theme& theme_named(std::string_view name)
{
  for (const Theme& theme : themes()) {
    if (name == theme.name)
      return theme;
  }
  return themes()[0];
}

inline bool known_theme_name(std::string_view name)
{
  for (const Theme& theme : themes()) {
    if (name == theme.name)
      return true;
  }
  return false;
}

}  // namespace codeit
