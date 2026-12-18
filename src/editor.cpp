/* SPDX-License-Identifier: Unlicense */

#include "editor.hpp"

#include "carets.hpp"
#include "highlight.hpp"
#include "minimap.hpp"

#include "Scintilla.h"

#define GTK
#include "ScintillaWidget.h"

#include <algorithm>
#include <string>

namespace codeit {
namespace {

const int kBookmark = 1;
const int kBookmarkMask = 1 << kBookmark;
const int kMinimapMargin = 2;
const int kMinimapPointSize = 6;

int eol_mode(LineEnding ending)
{
  if (ending == LineEnding::Cr)
    return SC_EOL_CR;
  if (ending == LineEnding::Crlf)
    return SC_EOL_CRLF;
  /* ATASCII, PETSCII, and Apple text keep LF in the editor. Save writes the
   * machine's break byte. */
  return SC_EOL_LF;
}

char fold_ascii(unsigned char ch)
{
  if (ch >= 'A' && ch <= 'Z')
    return static_cast<char>(ch - 'A' + 'a');
  return static_cast<char>(ch);
}

bool same_text(const std::string& left, const std::string& right, bool match_case)
{
  if (match_case)
    return left == right;
  if (left.size() != right.size())
    return false;
  for (std::size_t i = 0; i < left.size(); ++i) {
    if (fold_ascii(static_cast<unsigned char>(left[i])) !=
        fold_ascii(static_cast<unsigned char>(right[i])))
      return false;
  }
  return true;
}

bool is_brace(int ch)
{
  return ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}' || ch == '<' ||
         ch == '>';
}

}  // namespace

Editor::Editor()
{
  GtkWidget* raw = scintilla_new();
  widget_ = Gtk::manage(Glib::wrap(raw));
  sci_ = raw;
  widget_->set_hexpand(true);
  widget_->set_vexpand(true);
  g_signal_connect(raw, SCINTILLA_NOTIFY, G_CALLBACK(notify_cb), this);
  setup();
  widget_->signal_realize().connect([this] {
    fit_line_margin();
    fit_minimap();
  });
}

Editor::~Editor()
{
  disconnect();
}

Gtk::Widget& Editor::widget()
{
  return *widget_;
}

void Editor::load(const std::string& utf8, LineEnding ending)
{
  loading_ = true;
  send(SCI_SETUNDOCOLLECTION, 0, 0);
  send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
  send(SCI_SETEOLMODE, static_cast<unsigned long>(eol_mode(ending)), 0);
  send(SCI_CLEARALL, 0, 0);
  if (!utf8.empty())
    send(SCI_ADDTEXT, utf8.size(), reinterpret_cast<std::intptr_t>(utf8.data()));
  send(SCI_EMPTYUNDOBUFFER, 0, 0);
  send(SCI_SETSAVEPOINT, 0, 0);
  send(SCI_SETUNDOCOLLECTION, 1, 0);
  send(SCI_GOTOPOS, 0, 0);
  loading_ = false;
  fit_line_margin();
  fit_minimap();
  paint_minimap();
  match_braces();
  restyle();
}

std::string Editor::text() const
{
  const std::intptr_t len = send(SCI_GETTEXTLENGTH, 0, 0);
  if (len <= 0)
    return {};
  const auto address = send(SCI_GETCHARACTERPOINTER, 0, 0);
  const char* ptr = reinterpret_cast<const char*>(address);
  if (ptr == nullptr)
    return {};
  return std::string(ptr, static_cast<std::size_t>(len));
}

void Editor::insert_text(const std::string& utf8)
{
  send(SCI_REPLACESEL, 0, reinterpret_cast<std::intptr_t>(utf8.c_str()));
}

void Editor::set_on_change(std::function<void()> fn)
{
  on_change_ = std::move(fn);
}

bool Editor::modified() const
{
  return send(SCI_GETMODIFY, 0, 0) != 0;
}

bool Editor::can_undo() const
{
  return send(SCI_CANUNDO, 0, 0) != 0;
}

bool Editor::can_redo() const
{
  return send(SCI_CANREDO, 0, 0) != 0;
}

void Editor::undo()
{
  send(SCI_UNDO, 0, 0);
}

void Editor::redo()
{
  send(SCI_REDO, 0, 0);
}

void Editor::cut()
{
  send(SCI_CUT, 0, 0);
}

void Editor::copy()
{
  send(SCI_COPY, 0, 0);
}

void Editor::paste()
{
  send(SCI_PASTE, 0, 0);
}

void Editor::clear()
{
  send(SCI_CLEAR, 0, 0);
}

void Editor::select_all()
{
  send(SCI_SELECTALL, 0, 0);
}

void Editor::mark_saved()
{
  send(SCI_SETSAVEPOINT, 0, 0);
}

void Editor::focus()
{
  if (widget_ != nullptr)
    widget_->grab_focus();
}

void Editor::disconnect()
{
  if (sci_ == nullptr)
    return;
  g_signal_handlers_disconnect_by_data(sci_, this);
  sci_ = nullptr;
  widget_ = nullptr;
}

int Editor::line_count() const
{
  return static_cast<int>(send(SCI_GETLINECOUNT, 0, 0));
}

int Editor::current_line() const
{
  return line_of(send(SCI_GETCURRENTPOS, 0, 0)) + 1;
}

bool Editor::goto_line(int line)
{
  if (line < 1 || line > line_count())
    return false;
  send(SCI_GOTOLINE, static_cast<std::uintptr_t>(line - 1), 0);
  match_braces();
  return true;
}

int Editor::margin_width(int margin) const
{
  return static_cast<int>(send(SCI_GETMARGINWIDTHN, static_cast<std::uintptr_t>(margin), 0));
}

int Editor::margin_type(int margin) const
{
  return static_cast<int>(send(SCI_GETMARGINTYPEN, static_cast<std::uintptr_t>(margin), 0));
}

int Editor::edge_column() const
{
  return static_cast<int>(send(SCI_GETEDGECOLUMN, 0, 0));
}

int Editor::edge_mode() const
{
  return static_cast<int>(send(SCI_GETEDGEMODE, 0, 0));
}

bool Editor::find_next(const std::string& query, bool match_case, bool wrap)
{
  if (query.empty() || sci_ == nullptr)
    return false;
  const auto length = send(SCI_GETTEXTLENGTH, 0, 0);
  const auto anchor = send(SCI_GETANCHOR, 0, 0);
  const auto caret = send(SCI_GETCURRENTPOS, 0, 0);
  const auto from = std::max(anchor, caret);
  send(SCI_SETSEARCHFLAGS, match_case ? SCFIND_MATCHCASE : 0, 0);
  const auto search = [this, &query](std::intptr_t start, std::intptr_t end) {
    send(SCI_SETTARGETSTART, static_cast<std::uintptr_t>(start), 0);
    send(SCI_SETTARGETEND, static_cast<std::uintptr_t>(end), 0);
    return send(SCI_SEARCHINTARGET, query.size(), reinterpret_cast<std::intptr_t>(query.data()));
  };
  auto found = search(from, length);
  if (found < 0 && wrap && from > 0)
    found = search(0, from);
  if (found < 0)
    return false;
  const auto start = send(SCI_GETTARGETSTART, 0, 0);
  const auto end = send(SCI_GETTARGETEND, 0, 0);
  send(SCI_SETSEL, static_cast<std::uintptr_t>(start), end);
  send(SCI_SCROLLCARET, 0, 0);
  match_braces();
  return true;
}

int Editor::replace_one(const std::string& query, const std::string& replacement, bool match_case)
{
  if (query.empty())
    return -1;
  if (!selection_matches(query, match_case)) {
    if (!find_next(query, match_case, true))
      return -1;
    return 0;
  }
  send(SCI_REPLACESEL, 0, reinterpret_cast<std::intptr_t>(replacement.c_str()));
  find_next(query, match_case, true);
  return 1;
}

int Editor::replace_all(const std::string& query, const std::string& replacement, bool match_case)
{
  if (query.empty() || sci_ == nullptr)
    return 0;
  send(SCI_SETSEARCHFLAGS, match_case ? SCFIND_MATCHCASE : 0, 0);
  send(SCI_SETTARGETSTART, 0, 0);
  send(SCI_SETTARGETEND, static_cast<std::uintptr_t>(send(SCI_GETTEXTLENGTH, 0, 0)), 0);
  int count = 0;
  bool grouped = false;
  while (true) {
    const auto found =
        send(SCI_SEARCHINTARGET, query.size(), reinterpret_cast<std::intptr_t>(query.data()));
    if (found < 0)
      break;
    if (!grouped) {
      send(SCI_BEGINUNDOACTION, 0, 0);
      grouped = true;
    }
    const auto before_start = send(SCI_GETTARGETSTART, 0, 0);
    const auto before_length = send(SCI_GETTEXTLENGTH, 0, 0);
    send(SCI_REPLACETARGET, replacement.size(),
         reinterpret_cast<std::intptr_t>(replacement.c_str()));
    const auto after_end = send(SCI_GETTARGETEND, 0, 0);
    const auto after_length = send(SCI_GETTEXTLENGTH, 0, 0);
    if (after_end == before_start && after_length == before_length)
      break;
    send(SCI_SETTARGETSTART, static_cast<std::uintptr_t>(after_end), 0);
    send(SCI_SETTARGETEND, static_cast<std::uintptr_t>(send(SCI_GETTEXTLENGTH, 0, 0)), 0);
    ++count;
  }
  if (grouped)
    send(SCI_ENDUNDOACTION, 0, 0);
  return count;
}

void Editor::set_column_select(bool on)
{
  column_ = on;
  bind_shift_keys(on);
  if (!on) {
    const auto anchor = send(SCI_GETANCHOR, 0, 0);
    const auto caret = send(SCI_GETCURRENTPOS, 0, 0);
    send(SCI_SETSEL, static_cast<std::uintptr_t>(anchor), caret);
    return;
  }
  send(SCI_CHANGESELECTIONMODE, SC_SEL_RECTANGLE, 0);
  send(SCI_SETMOVEEXTENDSSELECTION, 0, 0);
}

bool Editor::column_select() const
{
  return column_;
}

void Editor::set_selection(int anchor, int caret)
{
  if (!column_) {
    send(SCI_SETSEL, static_cast<std::uintptr_t>(anchor), caret);
    return;
  }
  const int line_anchor = line_of(anchor);
  const int line_caret = line_of(caret);
  const int col_anchor = anchor - position_of_line(line_anchor);
  const int col_caret = caret - position_of_line(line_caret);
  const int col0 = std::min(col_anchor, col_caret);
  const int col1 = std::max(col_anchor, col_caret);
  const int first = std::min(line_anchor, line_caret);
  const int last = std::max(line_anchor, line_caret);
  send(SCI_CHANGESELECTIONMODE, SC_SEL_RECTANGLE, 0);
  bool placed = false;
  for (int line = first; line <= last; ++line) {
    const int origin = position_of_line(line);
    const int length = std::max(0, end_of_line(line) - origin);
    const int from = origin + std::min(col0, length);
    const int to = origin + std::min(col1, length);
    if (!placed) {
      send(SCI_SETSELECTION, static_cast<std::uintptr_t>(to), from);
      placed = true;
    } else {
      send(SCI_ADDSELECTION, static_cast<std::uintptr_t>(to), from);
    }
  }
  send(SCI_SCROLLCARET, 0, 0);
}

void Editor::add_caret_at(int position)
{
  const int length = static_cast<int>(send(SCI_GETTEXTLENGTH, 0, 0));
  if (position < 0)
    position = 0;
  if (position > length)
    position = length;
  send(SCI_ADDSELECTION, static_cast<std::uintptr_t>(position), position);
}

void Editor::add_caret()
{
  const int lines = line_count();
  const int target = extra_caret_line(current_line(), lines);
  int pos = position_of_line(target - 1);
  const int here = static_cast<int>(send(SCI_GETCURRENTPOS, 0, 0));
  if (pos == here)
    pos = end_of_line(line_of(here));
  if (pos == here && here > 0)
    pos = 0;
  add_caret_at(pos);
}

int Editor::caret_at(int index) const
{
  if (index < 0 || index >= selection_count())
    return -1;
  return static_cast<int>(send(SCI_GETSELECTIONNCARET, static_cast<std::uintptr_t>(index), 0));
}

std::string Editor::selection_text() const
{
  const auto len = send(SCI_GETSELTEXT, 0, 0);
  if (len <= 0)
    return {};
  std::string out(static_cast<std::size_t>(len) + 1, '\0');
  send(SCI_GETSELTEXT, 0, reinterpret_cast<std::intptr_t>(out.data()));
  out.resize(static_cast<std::size_t>(len));
  return out;
}

int Editor::selection_start() const
{
  const auto anchor = send(SCI_GETANCHOR, 0, 0);
  const auto caret = send(SCI_GETCURRENTPOS, 0, 0);
  return static_cast<int>(std::min(anchor, caret));
}

int Editor::selection_count() const
{
  return static_cast<int>(send(SCI_GETSELECTIONS, 0, 0));
}

void Editor::toggle_bookmark()
{
  toggle_bookmark_at(send(SCI_GETCURRENTPOS, 0, 0));
}

bool Editor::bookmark_on_line(int line) const
{
  if (line < 1 || line > line_count())
    return false;
  const auto marks = send(SCI_MARKERGET, static_cast<std::uintptr_t>(line - 1), 0);
  return (marks & kBookmarkMask) != 0;
}

bool Editor::goto_next_bookmark()
{
  const int line = line_of(send(SCI_GETCURRENTPOS, 0, 0));
  int next =
      static_cast<int>(send(SCI_MARKERNEXT, static_cast<std::uintptr_t>(line + 1), kBookmarkMask));
  if (next < 0)
    next = static_cast<int>(send(SCI_MARKERNEXT, 0, kBookmarkMask));
  if (next < 0)
    return false;
  send(SCI_GOTOLINE, static_cast<std::uintptr_t>(next), 0);
  match_braces();
  return true;
}

bool Editor::goto_previous_bookmark()
{
  const int line = line_of(send(SCI_GETCURRENTPOS, 0, 0));
  int prev = -1;
  if (line > 0)
    prev = static_cast<int>(
        send(SCI_MARKERPREVIOUS, static_cast<std::uintptr_t>(line - 1), kBookmarkMask));
  if (prev < 0)
    prev = static_cast<int>(send(SCI_MARKERPREVIOUS,
                                 static_cast<std::uintptr_t>(std::max(0, line_count() - 1)),
                                 kBookmarkMask));
  if (prev < 0)
    return false;
  send(SCI_GOTOLINE, static_cast<std::uintptr_t>(prev), 0);
  match_braces();
  return true;
}

int Editor::brace_here() const
{
  return brace_at_;
}

int Editor::brace_match() const
{
  return brace_other_;
}

void Editor::set_language(Language language)
{
  language_ = language;
  restyle();
}

Language Editor::language() const
{
  return language_;
}

int Editor::style_at(int pos) const
{
  if (pos < 0)
    return static_cast<int>(kStyleDefault);
  return static_cast<int>(send(SCI_GETSTYLEAT, static_cast<std::uintptr_t>(pos), 0));
}

void Editor::setup()
{
  send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
  send(SCI_SETEOLMODE, SC_EOL_LF, 0);
  send(SCI_STYLESETFONT, STYLE_DEFAULT, reinterpret_cast<std::intptr_t>("Monospace"));
  send(SCI_STYLESETSIZE, STYLE_DEFAULT, 10);
  send(SCI_STYLECLEARALL, 0, 0);
  const auto colour = [this](unsigned style, int fore, bool bold) {
    send(SCI_STYLESETFORE, style, fore);
    if (bold)
      send(SCI_STYLESETBOLD, style, 1);
  };
  colour(kStyleComment, 0x008000, false);
  colour(kStyleString, 0x1515A3, false);
  colour(kStyleKeyword, 0x800000, true);
  colour(kStyleNumber, 0x008080, false);
  colour(kStylePreprocessor, 0x800080, false);
  colour(kStyleHeading, 0x000080, true);
  colour(kStyleCode, 0x404040, false);
  send(SCI_STYLESETFONT, kMinimapStyle, reinterpret_cast<std::intptr_t>("Monospace"));
  send(SCI_STYLESETSIZE, kMinimapStyle, kMinimapPointSize);
  send(SCI_STYLESETFORE, kMinimapStyle, 0x404040);
  send(SCI_STYLESETBACK, kMinimapStyle, 0xE0E0E0);

  send(SCI_SETMARGINTYPEN, 0, SC_MARGIN_SYMBOL);
  send(SCI_SETMARGINWIDTHN, 0, 16);
  send(SCI_SETMARGINMASKN, 0, kBookmarkMask);
  send(SCI_SETMARGINSENSITIVEN, 0, 1);
  send(SCI_MARKERDEFINE, kBookmark, SC_MARK_BOOKMARK);
  send(SCI_MARKERSETBACK, kBookmark, 0xC06020);

  send(SCI_SETMARGINTYPEN, 1, SC_MARGIN_NUMBER);
  send(SCI_SETMARGINMASKN, 1, 0);
  send(SCI_SETMARGINSENSITIVEN, 1, 0);
  fit_line_margin();
  send(SCI_SETMARGINTYPEN, kMinimapMargin, SC_MARGIN_TEXT);
  send(SCI_SETMARGINMASKN, kMinimapMargin, 0);
  send(SCI_SETMARGINSENSITIVEN, kMinimapMargin, 0);
  fit_minimap();
  for (std::uintptr_t margin = 3; margin < 5; ++margin) {
    send(SCI_SETMARGINWIDTHN, margin, 0);
    send(SCI_SETMARGINSENSITIVEN, margin, 0);
  }

  send(SCI_SETEDGECOLUMN, 80, 0);
  send(SCI_SETEDGEMODE, EDGE_LINE, 0);
  send(SCI_SETEDGECOLOUR, 0xC0C0C0, 0);
  send(SCI_SETMULTIPLESELECTION, 1, 0);
  send(SCI_SETADDITIONALSELECTIONTYPING, 1, 0);
  send(SCI_SETMULTIPASTE, SC_MULTIPASTE_EACH, 0);

  const auto drop = [this](unsigned key, unsigned mods) {
    send(SCI_CLEARCMDKEY,
         static_cast<std::uintptr_t>(key) | (static_cast<std::uintptr_t>(mods) << 16), 0);
  };
  drop(static_cast<unsigned>('Z'), SCMOD_CTRL);
  drop(static_cast<unsigned>('Y'), SCMOD_CTRL);
  drop(static_cast<unsigned>('X'), SCMOD_CTRL);
  drop(static_cast<unsigned>('C'), SCMOD_CTRL);
  drop(static_cast<unsigned>('V'), SCMOD_CTRL);
  drop(static_cast<unsigned>('A'), SCMOD_CTRL);
  drop(static_cast<unsigned>('Z'), SCMOD_CTRL | SCMOD_SHIFT);
  drop(SCK_DELETE, 0);
  drop(SCK_DELETE, SCMOD_SHIFT);

  chrome_line_fore_ = static_cast<int>(send(SCI_STYLEGETFORE, STYLE_LINENUMBER, 0));
  chrome_line_back_ = static_cast<int>(send(SCI_STYLEGETBACK, STYLE_LINENUMBER, 0));
  chrome_brace_fore_ = static_cast<int>(send(SCI_STYLEGETFORE, STYLE_BRACELIGHT, 0));
  chrome_brace_back_ = static_cast<int>(send(SCI_STYLEGETBACK, STYLE_BRACELIGHT, 0));
  chrome_bad_fore_ = static_cast<int>(send(SCI_STYLEGETFORE, STYLE_BRACEBAD, 0));
  chrome_bad_back_ = static_cast<int>(send(SCI_STYLEGETBACK, STYLE_BRACEBAD, 0));
}

void Editor::apply_theme(const Theme& theme)
{
  const auto paint = [this](unsigned style, int fore, int back, bool bold) {
    send(SCI_STYLESETFORE, style, fore);
    send(SCI_STYLESETBACK, style, back);
    send(SCI_STYLESETBOLD, style, bold ? 1 : 0);
  };
  paint(STYLE_DEFAULT, theme.ink, theme.paper, false);
  paint(kStyleDefault, theme.ink, theme.paper, false);
  paint(kStyleComment, theme.comment, theme.paper, false);
  paint(kStyleString, theme.string, theme.paper, false);
  paint(kStyleKeyword, theme.keyword, theme.paper, true);
  paint(kStyleNumber, theme.number, theme.paper, false);
  paint(kStylePreprocessor, theme.preprocessor, theme.paper, false);
  paint(kStyleHeading, theme.heading, theme.paper, true);
  paint(kStyleCode, theme.code, theme.paper, false);
  send(SCI_STYLESETFORE, static_cast<std::uintptr_t>(kMinimapStyle), theme.minimap_fore);
  send(SCI_STYLESETBACK, static_cast<std::uintptr_t>(kMinimapStyle), theme.minimap_back);

  if (theme.chrome_gutter) {
    send(SCI_STYLESETFORE, STYLE_LINENUMBER, chrome_line_fore_);
    send(SCI_STYLESETBACK, STYLE_LINENUMBER, chrome_line_back_);
    send(SCI_STYLESETFORE, STYLE_BRACELIGHT, chrome_brace_fore_);
    send(SCI_STYLESETBACK, STYLE_BRACELIGHT, chrome_brace_back_);
    send(SCI_STYLESETFORE, STYLE_BRACEBAD, chrome_bad_fore_);
    send(SCI_STYLESETBACK, STYLE_BRACEBAD, chrome_bad_back_);
    send(SCI_SETSELFORE, 0, 0);
    send(SCI_SETSELBACK, 0, 0);
    send(SCI_SETWHITESPACEFORE, 0, 0);
    send(SCI_SETWHITESPACEBACK, 0, 0);
  } else {
    send(SCI_STYLESETFORE, STYLE_LINENUMBER, theme.line_fore);
    send(SCI_STYLESETBACK, STYLE_LINENUMBER, theme.gutter);
    send(SCI_STYLESETFORE, STYLE_BRACELIGHT, theme.keyword);
    send(SCI_STYLESETBACK, STYLE_BRACELIGHT, theme.brace_back);
    send(SCI_STYLESETFORE, STYLE_BRACEBAD, 0x3333D0);
    send(SCI_STYLESETBACK, STYLE_BRACEBAD, theme.paper);
    send(SCI_SETSELFORE, 1, theme.ink);
    send(SCI_SETSELBACK, 1, theme.selection);
    send(SCI_SETADDITIONALSELFORE, static_cast<std::uintptr_t>(theme.ink), 0);
    send(SCI_SETADDITIONALSELBACK, static_cast<std::uintptr_t>(theme.selection), 0);
    send(SCI_SETWHITESPACEFORE, 1, theme.code);
    send(SCI_SETWHITESPACEBACK, 1, theme.paper);
  }
  send(SCI_SETCARETFORE, static_cast<std::uintptr_t>(theme.caret), 0);
  send(SCI_SETEDGECOLOUR, static_cast<std::uintptr_t>(theme.edge), 0);
  send(SCI_MARKERSETBACK, kBookmark, theme.bookmark);
}

int Editor::style_fore(int style) const
{
  return static_cast<int>(send(SCI_STYLEGETFORE, static_cast<std::uintptr_t>(style), 0));
}

int Editor::style_back(int style) const
{
  return static_cast<int>(send(SCI_STYLEGETBACK, static_cast<std::uintptr_t>(style), 0));
}

int Editor::caret_fore() const
{
  return static_cast<int>(send(SCI_GETCARETFORE, 0, 0));
}

int Editor::edge_colour() const
{
  return static_cast<int>(send(SCI_GETEDGECOLOUR, 0, 0));
}

void Editor::restyle()
{
  if (styling_ || sci_ == nullptr)
    return;
  styling_ = true;
  const std::string body = text();
  const std::vector<unsigned char> styles = highlight(language_, body);
  if (!styles.empty()) {
    send(SCI_STARTSTYLING, 0, 0);
    send(SCI_SETSTYLINGEX, styles.size(), reinterpret_cast<std::intptr_t>(styles.data()));
  }
  styling_ = false;
}

void Editor::note_activity()
{
  if (loading_ || !on_change_)
    return;
  on_change_();
}

void Editor::fit_line_margin()
{
  int lines = line_count();
  if (lines < 1)
    lines = 1;
  int digits = 1;
  for (int value = lines; value >= 10; value /= 10)
    ++digits;
  const std::string sample(static_cast<std::size_t>(digits + 1), '9');
  int width = static_cast<int>(
      send(SCI_TEXTWIDTH, STYLE_LINENUMBER, reinterpret_cast<std::intptr_t>(sample.c_str())));
  if (width <= 0)
    width = (digits + 1) * 8;
  send(SCI_SETMARGINWIDTHN, 1, width);
}

void Editor::fit_minimap()
{
  const std::string sample(static_cast<std::size_t>(kMinimapColumns), '#');
  int width = static_cast<int>(send(SCI_TEXTWIDTH, static_cast<std::uintptr_t>(kMinimapStyle),
                                    reinterpret_cast<std::intptr_t>(sample.c_str())));
  if (width < 8)
    width = kMinimapColumns * 3;
  else
    width += 2;
  send(SCI_SETMARGINWIDTHN, kMinimapMargin, width);
}

void Editor::paint_minimap()
{
  if (painting_ || sci_ == nullptr)
    return;
  painting_ = true;
  const std::string body = text();
  const int lines = line_count();
  for (int line = 0; line < lines; ++line) {
    const int start = position_of_line(line);
    const int end = end_of_line(line);
    std::string_view slice;
    if (start >= 0 && end >= start && static_cast<std::size_t>(start) <= body.size()) {
      const auto from = static_cast<std::size_t>(start);
      auto count = static_cast<std::size_t>(end - start);
      if (from + count > body.size())
        count = body.size() - from;
      slice = std::string_view(body).substr(from, count);
    }
    const std::string bar = minimap_bar(slice);
    send(SCI_MARGINSETSTYLE, static_cast<std::uintptr_t>(line), kMinimapStyle);
    send(SCI_MARGINSETTEXT, static_cast<std::uintptr_t>(line),
         reinterpret_cast<std::intptr_t>(bar.c_str()));
  }
  painting_ = false;
}

std::string Editor::margin_text(int line) const
{
  if (line < 0)
    return {};
  const auto len = send(SCI_MARGINGETTEXT, static_cast<std::uintptr_t>(line), 0);
  if (len <= 0)
    return {};
  std::string out(static_cast<std::size_t>(len), '\0');
  send(SCI_MARGINGETTEXT, static_cast<std::uintptr_t>(line),
       reinterpret_cast<std::intptr_t>(out.data()));
  return out;
}

void Editor::match_braces()
{
  if (bracing_ || loading_ || sci_ == nullptr)
    return;
  bracing_ = true;
  const auto caret = send(SCI_GETCURRENTPOS, 0, 0);
  int here = -1;
  if (caret > 0 &&
      is_brace(static_cast<int>(send(SCI_GETCHARAT, static_cast<std::uintptr_t>(caret - 1), 0))))
    here = static_cast<int>(caret - 1);
  else if (is_brace(static_cast<int>(send(SCI_GETCHARAT, static_cast<std::uintptr_t>(caret), 0))))
    here = static_cast<int>(caret);
  brace_at_ = here;
  if (here < 0) {
    brace_other_ = -1;
    send(SCI_BRACEHIGHLIGHT, static_cast<std::uintptr_t>(-1), static_cast<std::intptr_t>(-1));
  } else {
    const auto other = send(SCI_BRACEMATCH, static_cast<std::uintptr_t>(here), 0);
    brace_other_ = static_cast<int>(other);
    if (other < 0)
      send(SCI_BRACEBADLIGHT, static_cast<std::uintptr_t>(here), 0);
    else
      send(SCI_BRACEHIGHLIGHT, static_cast<std::uintptr_t>(here), other);
  }
  bracing_ = false;
}

void Editor::bind_shift_keys(bool column)
{
  const auto bind = [this](unsigned key, unsigned command) {
    send(SCI_ASSIGNCMDKEY,
         static_cast<std::uintptr_t>(key) | (static_cast<std::uintptr_t>(SCMOD_SHIFT) << 16),
         static_cast<std::intptr_t>(command));
  };
  if (column) {
    bind(SCK_LEFT, SCI_CHARLEFTRECTEXTEND);
    bind(SCK_RIGHT, SCI_CHARRIGHTRECTEXTEND);
    bind(SCK_UP, SCI_LINEUPRECTEXTEND);
    bind(SCK_DOWN, SCI_LINEDOWNRECTEXTEND);
    bind(SCK_HOME, SCI_VCHOMERECTEXTEND);
    bind(SCK_END, SCI_LINEENDRECTEXTEND);
    bind(SCK_PRIOR, SCI_PAGEUPRECTEXTEND);
    bind(SCK_NEXT, SCI_PAGEDOWNRECTEXTEND);
    return;
  }
  bind(SCK_LEFT, SCI_CHARLEFTEXTEND);
  bind(SCK_RIGHT, SCI_CHARRIGHTEXTEND);
  bind(SCK_UP, SCI_LINEUPEXTEND);
  bind(SCK_DOWN, SCI_LINEDOWNEXTEND);
  bind(SCK_HOME, SCI_VCHOMEEXTEND);
  bind(SCK_END, SCI_LINEENDEXTEND);
  bind(SCK_PRIOR, SCI_PAGEUPEXTEND);
  bind(SCK_NEXT, SCI_PAGEDOWNEXTEND);
}

void Editor::toggle_bookmark_at(std::intptr_t pos)
{
  const auto line = static_cast<std::uintptr_t>(line_of(pos));
  const auto marks = send(SCI_MARKERGET, line, 0);
  if ((marks & kBookmarkMask) != 0)
    send(SCI_MARKERDELETE, line, kBookmark);
  else
    send(SCI_MARKERADD, line, kBookmark);
}

int Editor::line_of(std::intptr_t pos) const
{
  if (pos < 0)
    pos = 0;
  return static_cast<int>(send(SCI_LINEFROMPOSITION, static_cast<std::uintptr_t>(pos), 0));
}

int Editor::position_of_line(int line) const
{
  return static_cast<int>(send(SCI_POSITIONFROMLINE, static_cast<std::uintptr_t>(line), 0));
}

int Editor::end_of_line(int line) const
{
  return static_cast<int>(send(SCI_GETLINEENDPOSITION, static_cast<std::uintptr_t>(line), 0));
}

bool Editor::selection_matches(const std::string& query, bool match_case) const
{
  return same_text(selection_text(), query, match_case);
}

std::intptr_t Editor::send(unsigned message, std::uintptr_t wparam, std::intptr_t lparam) const
{
  if (sci_ == nullptr)
    return 0;
  return scintilla_send_message(static_cast<ScintillaObject*>(sci_), message, wparam, lparam);
}

void Editor::notify_cb(void*, int, void* note, void* data)
{
  if (note == nullptr || data == nullptr)
    return;
  auto* editor = static_cast<Editor*>(data);
  const auto* scn = static_cast<const SCNotification*>(note);
  const unsigned code = scn->nmhdr.code;
  if (editor->loading_) {
    if (code == SCN_MODIFIED && scn->linesAdded != 0)
      editor->fit_line_margin();
    return;
  }
  if (code == SCN_UPDATEUI) {
    editor->match_braces();
    return;
  }
  if (code == SCN_MARGINCLICK) {
    if (scn->margin == 0)
      editor->toggle_bookmark_at(scn->position);
    return;
  }
  if (code == SCN_SAVEPOINTREACHED || code == SCN_SAVEPOINTLEFT) {
    editor->note_activity();
    return;
  }
  if (code == SCN_MODIFIED) {
    if (scn->linesAdded != 0)
      editor->fit_line_margin();
    const int mod = scn->modificationType;
    if (!editor->styling_ && (mod & (SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT)) != 0) {
      editor->restyle();
      editor->paint_minimap();
    }
    if (!editor->styling_)
      editor->note_activity();
  }
}

}  // namespace codeit
