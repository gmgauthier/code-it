/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "text_file.hpp"

#include <gtkmm.h>

#include <cstdint>
#include <functional>
#include <string>

namespace codeit {

/* One Scintilla buffer. The application stays C++17 and uses the C API.
 * Line-number margins stay at width 0 until M2. */
class Editor {
 public:
  Editor();
  ~Editor();
  Editor(const Editor&) = delete;
  Editor& operator=(const Editor&) = delete;

  Gtk::Widget& widget();
  void load(const std::string& utf8, LineEnding ending);
  std::string text() const;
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

 private:
  void setup();
  void note_activity();
  std::intptr_t send(unsigned message, std::uintptr_t wparam = 0, std::intptr_t lparam = 0) const;
  static void notify_cb(void* widget, int id, void* note, void* data);

  Gtk::Widget* widget_ = nullptr;
  void* sci_ = nullptr;
  std::function<void()> on_change_;
  bool loading_ = false;
};

}  // namespace codeit
