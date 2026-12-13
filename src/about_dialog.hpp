/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <gtkmm.h>

namespace codeit {

class AboutDialog : public Gtk::Dialog {
 public:
  explicit AboutDialog(Gtk::Window& parent);
};

}  // namespace codeit
