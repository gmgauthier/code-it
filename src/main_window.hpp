/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "editor.hpp"
#include "settings.hpp"

#include <gtkmm.h>

#include <memory>
#include <string>
#include <vector>

namespace codeit {

class MainWindow : public Gtk::Window {
 public:
  MainWindow();

 private:
  struct Buffer {
    std::unique_ptr<Editor> editor;
    Gtk::Label* label = nullptr;
    int id = 0;
    std::string path;
    std::string name;
    Encoding encoding = Encoding::Utf8;
    LineEnding ending = LineEnding::Lf;
    bool bom = false;
  };

  void build_menu();
  void build_toolbar();
  void build_panes();
  Gtk::MenuItem* add_item(Gtk::Menu& menu, const Glib::ustring& label,
                          const sigc::slot<void()>& slot, bool sensitive, guint key = 0,
                          Gdk::ModifierType mods = Gdk::ModifierType(0));
  Gtk::ToolButton* add_tool(const char* icon, const char* tip, const sigc::slot<void()>& slot,
                            bool sensitive);
  void add_separator();
  Gtk::Widget* blank_page();
  void place_panes();
  void remember_size();
  void save_size();
  void on_about();
  void on_quit();
  void on_new();
  void on_open();
  void on_save();
  void on_save_as();
  void on_close();
  void on_undo();
  void on_redo();
  void on_cut();
  void on_copy();
  void on_paste();
  void on_clear();
  void on_select_all();
  void open_path(const std::string& path);
  void add_buffer(const TextFile& file, const std::string& path, const std::string& name);
  void close_id(int id);
  void close_at(int index);
  bool confirm_close(Buffer& buffer);
  bool save_buffer(Buffer& buffer);
  bool save_as(Buffer& buffer);
  bool write_buffer(Buffer& buffer, const std::string& path);
  bool confirm_quit();
  void remember(const std::string& path);
  void rebuild_recent();
  void paint(Buffer& buffer);
  void refresh_actions();
  void on_editor_changed(Editor* editor);
  void tell(const Glib::ustring& message);
  Buffer* current();
  std::string fresh_name() const;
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
  Gtk::Notebook editor_book_;
  Gtk::Notebook utility_;
  Gtk::Separator status_rule_{Gtk::ORIENTATION_HORIZONTAL};
  Gtk::Box status_{Gtk::ORIENTATION_HORIZONTAL, 0};
  Gtk::Label ready_;
  Glib::RefPtr<Gtk::AccelGroup> accel_;
  Gtk::Menu* file_menu_ = nullptr;
  Gtk::SeparatorMenuItem* recent_top_ = nullptr;
  Gtk::SeparatorMenuItem* recent_end_ = nullptr;
  Gtk::MenuItem* save_item_ = nullptr;
  Gtk::MenuItem* undo_item_ = nullptr;
  Gtk::MenuItem* redo_item_ = nullptr;
  Gtk::MenuItem* cut_item_ = nullptr;
  Gtk::MenuItem* copy_item_ = nullptr;
  Gtk::MenuItem* paste_item_ = nullptr;
  Gtk::MenuItem* delete_item_ = nullptr;
  Gtk::MenuItem* select_all_item_ = nullptr;
  Gtk::ToolButton* save_tool_ = nullptr;
  Gtk::ToolButton* cut_tool_ = nullptr;
  Gtk::ToolButton* copy_tool_ = nullptr;
  Gtk::ToolButton* paste_tool_ = nullptr;
  Gtk::ToolButton* undo_tool_ = nullptr;
  Gtk::ToolButton* redo_tool_ = nullptr;
  std::vector<std::unique_ptr<Buffer>> buffers_;
  Settings settings_;
  sigc::connection place_timer_;
  std::vector<sigc::connection> close_idles_;
  bool placed_ = false;
  int next_id_ = 1;
};

}  // namespace codeit
