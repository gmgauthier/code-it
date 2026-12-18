/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "language.hpp"
#include "text_file.hpp"
#include "theme.hpp"

#include <gtkmm.h>

#include <cstdint>
#include <functional>
#include <string>

namespace codeit {

/* One Scintilla buffer. The application stays C++17 and uses the C API. */
class Editor {
 public:
  Editor();
  ~Editor();
  Editor(const Editor&) = delete;
  Editor& operator=(const Editor&) = delete;

  Gtk::Widget& widget();
  void load(const std::string& utf8, LineEnding ending);
  std::string text() const;
  void insert_text(const std::string& utf8);
  void set_on_change(std::function<void()> fn);
  bool modified() const;
  bool can_undo() const;
  bool can_redo() const;
  void undo();
  void redo();
  void cut();
  void copy();
  void paste();
  void clear();
  void select_all();
  void mark_saved();
  void focus();
  void disconnect();

  int line_count() const;
  int current_line() const;
  bool goto_line(int line);
  int margin_width(int margin) const;
  int margin_type(int margin) const;
  std::string margin_text(int line) const;
  int edge_column() const;
  int edge_mode() const;

  bool find_next(const std::string& query, bool match_case, bool wrap);
  /* -1 when nothing matches, 0 when the match is only selected, 1 when replaced. */
  int replace_one(const std::string& query, const std::string& replacement, bool match_case);
  int replace_all(const std::string& query, const std::string& replacement, bool match_case);

  void set_column_select(bool on);
  bool column_select() const;
  void set_selection(int anchor, int caret);
  void add_caret_at(int position);
  void add_caret();
  int caret_at(int index) const;
  std::string selection_text() const;
  int selection_start() const;
  int selection_count() const;

  void toggle_bookmark();
  bool bookmark_on_line(int line) const;
  bool goto_next_bookmark();
  bool goto_previous_bookmark();

  int brace_here() const;
  int brace_match() const;

  void set_language(Language language);
  Language language() const;
  int style_at(int pos) const;
  void apply_theme(const Theme& theme);
  int style_fore(int style) const;
  int style_back(int style) const;
  int caret_fore() const;
  int edge_colour() const;

 private:
  void setup();
  void restyle();
  void note_activity();
  void fit_line_margin();
  void fit_minimap();
  void paint_minimap();
  void match_braces();
  void bind_shift_keys(bool column);
  void toggle_bookmark_at(std::intptr_t pos);
  int line_of(std::intptr_t pos) const;
  int position_of_line(int line) const;
  int end_of_line(int line) const;
  bool selection_matches(const std::string& query, bool match_case) const;
  std::intptr_t send(unsigned message, std::uintptr_t wparam = 0, std::intptr_t lparam = 0) const;
  static void notify_cb(void* widget, int id, void* note, void* data);

  Gtk::Widget* widget_ = nullptr;
  void* sci_ = nullptr;
  std::function<void()> on_change_;
  bool loading_ = false;
  bool bracing_ = false;
  bool styling_ = false;
  bool painting_ = false;
  bool column_ = false;
  Language language_ = Language::Plain;
  int brace_at_ = -1;
  int brace_other_ = -1;
  int chrome_line_fore_ = 0;
  int chrome_line_back_ = 0xE0E0E0;
  int chrome_brace_fore_ = 0;
  int chrome_brace_back_ = 0xFFFFFF;
  int chrome_bad_fore_ = 0;
  int chrome_bad_back_ = 0xFFFFFF;
};

}  // namespace codeit
