/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "settings.hpp"

#include <gtkmm.h>

namespace codeit {

class MainWindow : public Gtk::Window {
 public:
  MainWindow();

 private:
  void build_menu();
  void build_toolbar();
  void build_panes();
  Gtk::MenuItem* add_item(Gtk::Menu& menu, const Glib::ustring& label,
                          const sigc::slot<void()>& slot, bool sensitive, guint key = 0,
                          Gdk::ModifierType mods = Gdk::ModifierType(0));
  void add_tool(const char* icon, const char* tip);
  void add_separator();
  Gtk::Widget* blank_page();
  void place_panes();
  void remember_size();
  void save_size();
  void on_about();
  void on_quit();
  bool on_configure_event(GdkEventConfigure* event) override;
  bool on_delete_event(GdkEventAny* event) override;
  void on_map() override;

  class FileColumns : public Gtk::TreeModel::ColumnRecord {
   public:
    FileColumns()
    {
      add(name);
    }
    Gtk::TreeModelColumn<Glib::ustring> name;
  };

  Gtk::Box root_{Gtk::ORIENTATION_VERTICAL, 0};
  Gtk::MenuBar menubar_;
  Gtk::Toolbar toolbar_;
  Gtk::Paned file_split_{Gtk::ORIENTATION_HORIZONTAL};
  Gtk::Paned edit_split_{Gtk::ORIENTATION_VERTICAL};
  Gtk::ScrolledWindow file_scroll_;
  FileColumns file_columns_;
  Glib::RefPtr<Gtk::ListStore> files_;
  Gtk::TreeView file_list_;
  Gtk::ScrolledWindow editor_scroll_;
  Gtk::TextView editor_;
  Gtk::Notebook utility_;
  Gtk::Separator status_rule_{Gtk::ORIENTATION_HORIZONTAL};
  Gtk::Box status_{Gtk::ORIENTATION_HORIZONTAL, 0};
  Gtk::Label ready_;
  Glib::RefPtr<Gtk::AccelGroup> accel_;
  Settings settings_;
  sigc::connection place_timer_;
  bool placed_ = false;
};

}  // namespace codeit
