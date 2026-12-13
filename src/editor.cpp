/* SPDX-License-Identifier: Unlicense */

#include "editor.hpp"

#include "Scintilla.h"

#define GTK
#include "ScintillaWidget.h"

namespace codeit {
namespace {

int eol_mode(LineEnding ending)
{
  if (ending == LineEnding::Cr)
    return SC_EOL_CR;
  if (ending == LineEnding::Crlf)
    return SC_EOL_CRLF;
  return SC_EOL_LF;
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

void Editor::setup()
{
  send(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
  send(SCI_SETEOLMODE, SC_EOL_LF, 0);
  send(SCI_STYLESETFONT, STYLE_DEFAULT, reinterpret_cast<std::intptr_t>("Monospace"));
  send(SCI_STYLESETSIZE, STYLE_DEFAULT, 10);
  send(SCI_STYLECLEARALL, 0, 0);
  for (std::uintptr_t margin = 0; margin < 5; ++margin)
    send(SCI_SETMARGINWIDTHN, margin, 0);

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
}

void Editor::note_activity()
{
  if (loading_ || !on_change_)
    return;
  on_change_();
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
  const auto* scn = static_cast<const SCNotification*>(note);
  const unsigned code = scn->nmhdr.code;
  if (code != SCN_SAVEPOINTREACHED && code != SCN_SAVEPOINTLEFT && code != SCN_MODIFIED)
    return;
  static_cast<Editor*>(data)->note_activity();
}

}  // namespace codeit
