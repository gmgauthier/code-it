/* SPDX-License-Identifier: Unlicense */

#include "about_dialog.hpp"
#include "config.hpp"

namespace codeit {

AboutDialog::AboutDialog(Gtk::Window& parent)
    : Gtk::Dialog("About Code-It", parent, true)
{
  set_resizable(false);
  add_button("_Close", Gtk::RESPONSE_CLOSE);
  set_default_response(Gtk::RESPONSE_CLOSE);

  auto* box = get_content_area();
  box->set_border_width(16);
  box->set_spacing(10);

  auto* title = Gtk::manage(new Gtk::Label());
  title->set_markup("<b>Code-It " VERSION "</b>");
  box->pack_start(*title, Gtk::PACK_SHRINK);

  auto* line = Gtk::manage(new Gtk::Label(
      "Code-It is a programmer's editor for The Lunduke Computer Operating System."));
  line->set_line_wrap(true);
  line->set_max_width_chars(52);
  box->pack_start(*line, Gtk::PACK_SHRINK);

  auto* guest = Gtk::manage(
      new Gtk::Label("Third-party software written for LCOS. Not LCOS house software."));
  guest->set_line_wrap(true);
  guest->set_max_width_chars(52);
  box->pack_start(*guest, Gtk::PACK_SHRINK);

  auto* license = Gtk::manage(new Gtk::Label("Released under The Unlicense."));
  box->pack_start(*license, Gtk::PACK_SHRINK);

  show_all_children();
}

}  // namespace codeit
