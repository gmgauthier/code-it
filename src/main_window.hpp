/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "catalog.hpp"
#include "clips.hpp"
#include "editor.hpp"
#include "find_files.hpp"
#include "project.hpp"
#include "settings.hpp"
#include "symbols.hpp"

#include <gtkmm.h>

#include <memory>
#include <string>
#include <vector>

namespace codeit {

enum class EditorMode { Traditional, EightBit, SixteenBit };
enum class Machine { AtariSt, Amiga, Macintosh, Intel8086 };
enum class EightMachine { Atari, Commodore, AppleII };

class UiProbe;

class MainWindow : public Gtk::Window {
 public:
  MainWindow();
  ~MainWindow() override;

 private:
  friend class UiProbe;
  struct Buffer {
    std::unique_ptr<Editor> editor;
    Gtk::Label* label = nullptr;
    int id = 0;
    std::string path;
    std::string name;
    Encoding encoding = Encoding::Utf8;
    LineEnding ending = LineEnding::Lf;
    bool bom = false;
    Language language = Language::Plain;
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
  void place_panes();
  void set_file_list_open(bool open);
  bool any_open_file() const;
  void restore_open();
  void restore_project();
  void note_open();
  void note_project();
  void save_settings();
  int file_caret_width();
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
  void on_mode_traditional();
  void on_mode_eight_bit();
  void on_mode_sixteen_bit();
  void on_machine_st();
  void on_machine_amiga();
  void on_machine_mac();
  void on_machine_8086();
  void on_eight_atari();
  void on_eight_commodore();
  void on_eight_apple();
  void show_mode();
  void on_atari_basic();
  void on_mos6502();
  void on_action();
  void on_m68000();
  void on_rmaker();
  void on_cbm2();
  void on_applesoft();
  void on_turbo();
  void on_cbm35();
  void on_cbm7();
  void on_check();
  void on_column_select();
  void on_add_caret();
  void on_toggle_bookmark();
  void on_next_bookmark();
  void on_previous_bookmark();
  void on_find();
  void on_replace();
  void on_find_in_files();
  void on_goto();
  void ensure_find_dialog();
  void show_find_dialog(bool replace);
  void on_find_response(int response);
  void apply_find(int response);
  void run_find_in_files(const std::string& folder, const std::string& query, bool match_case,
                         std::size_t limit);
  void open_hit(const std::string& path, int line);
  void show_find_page();
  void refresh_symbols();
  void refresh_clips();
  void set_status(const Glib::ustring& message);
  std::string suggest_folder();
  void open_path(const std::string& path);
  void on_open_folder();
  void open_folder(const std::string& path);
  void close_project();
  void on_assemble();
  void on_debug();
  void on_build();
  void run_tool(const std::string& name);
  void run_project_tool(const std::string& command, const std::string& directory,
                        const std::string& pattern);
  void fill_files(const std::vector<ProjectNode>& nodes, const Gtk::TreeModel::iterator& parent);
  void show_catalog(const std::string& path, const Catalog& catalog);
  void attach_catalogs(std::vector<ProjectNode>& nodes);
  void rebuild_tools();
  void clear_tool_items();
  void open_note(const std::string& path, int line);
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
  void choose_theme(const char* name);
  void paint_theme(Editor& editor);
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
      add(path);
      add(directory);
    }
    Gtk::TreeModelColumn<Glib::ustring> name;
    Gtk::TreeModelColumn<Glib::ustring> path;
    Gtk::TreeModelColumn<bool> directory;
  };

  class HitColumns : public Gtk::TreeModel::ColumnRecord {
   public:
    HitColumns()
    {
      add(file);
      add(line);
      add(text);
      add(path);
    }
    Gtk::TreeModelColumn<Glib::ustring> file;
    Gtk::TreeModelColumn<int> line;
    Gtk::TreeModelColumn<Glib::ustring> text;
    Gtk::TreeModelColumn<Glib::ustring> path;
  };

  class SymbolColumns : public Gtk::TreeModel::ColumnRecord {
   public:
    SymbolColumns()
    {
      add(name);
      add(kind);
      add(line);
    }
    Gtk::TreeModelColumn<Glib::ustring> name;
    Gtk::TreeModelColumn<Glib::ustring> kind;
    Gtk::TreeModelColumn<int> line;
  };

  class ClipColumns : public Gtk::TreeModel::ColumnRecord {
   public:
    ClipColumns()
    {
      add(name);
      add(path);
    }
    Gtk::TreeModelColumn<Glib::ustring> name;
    Gtk::TreeModelColumn<Glib::ustring> path;
  };

  static constexpr int kFindNext = 1;
  static constexpr int kReplaceOne = 2;
  static constexpr int kReplaceAll = 3;

  Gtk::Box root_{Gtk::ORIENTATION_VERTICAL, 0};
  Gtk::MenuBar menubar_;
  Gtk::Toolbar toolbar_;
  Gtk::Paned file_split_{Gtk::ORIENTATION_HORIZONTAL};
  Gtk::Paned edit_split_{Gtk::ORIENTATION_VERTICAL};
  Gtk::Box file_pane_{Gtk::ORIENTATION_VERTICAL, 0};
  Gtk::Button file_list_toggle_;
  Glib::RefPtr<Gtk::CssProvider> file_caret_css_;
  Gtk::ScrolledWindow file_scroll_;
  bool file_list_open_ = false;
  int file_list_width_ = 220;
  FileColumns file_columns_;
  Glib::RefPtr<Gtk::TreeStore> files_;
  Gtk::TreeView file_list_;
  Gtk::Notebook editor_book_;
  Gtk::Notebook utility_;
  HitColumns hit_columns_;
  Glib::RefPtr<Gtk::ListStore> hits_;
  Gtk::TreeView hit_list_;
  Glib::RefPtr<Gtk::ListStore> notes_;
  Gtk::TreeView note_list_;
  Gtk::Separator status_rule_{Gtk::ORIENTATION_HORIZONTAL};
  Gtk::Box status_{Gtk::ORIENTATION_HORIZONTAL, 0};
  Gtk::Label ready_;
  Gtk::Label language_label_;
  Gtk::Label mode_label_;
  std::string theme_name_ = "Paper";
  Gtk::RadioMenuItem::Group theme_group_;
  EditorMode mode_ = EditorMode::Traditional;
  Machine machine_ = Machine::AtariSt;
  EightMachine eight_machine_ = EightMachine::Atari;
  Gtk::RadioMenuItem::Group mode_group_;
  Gtk::RadioMenuItem::Group machine_group_;
  Gtk::RadioMenuItem::Group eight_group_;
  Gtk::RadioMenuItem* traditional_item_ = nullptr;
  Gtk::RadioMenuItem* eight_bit_item_ = nullptr;
  Gtk::RadioMenuItem* sixteen_bit_item_ = nullptr;
  Gtk::RadioMenuItem* atari_item_ = nullptr;
  Gtk::RadioMenuItem* commodore_item_ = nullptr;
  Gtk::RadioMenuItem* apple_item_ = nullptr;
  Gtk::RadioMenuItem* st_item_ = nullptr;
  Gtk::RadioMenuItem* amiga_item_ = nullptr;
  Gtk::RadioMenuItem* mac_item_ = nullptr;
  Gtk::RadioMenuItem* pc_item_ = nullptr;
  SymbolColumns symbol_columns_;
  Glib::RefPtr<Gtk::ListStore> symbols_;
  Gtk::TreeView symbol_list_;
  ClipColumns clip_columns_;
  Glib::RefPtr<Gtk::ListStore> clips_;
  Gtk::TreeView clip_list_;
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
  Gtk::CheckMenuItem* column_item_ = nullptr;
  Gtk::MenuItem* caret_item_ = nullptr;
  Gtk::MenuItem* bookmark_item_ = nullptr;
  Gtk::MenuItem* next_bookmark_item_ = nullptr;
  Gtk::MenuItem* prev_bookmark_item_ = nullptr;
  Gtk::MenuItem* find_item_ = nullptr;
  Gtk::MenuItem* replace_item_ = nullptr;
  Gtk::MenuItem* find_in_files_item_ = nullptr;
  Gtk::MenuItem* goto_item_ = nullptr;
  Gtk::ToolButton* save_tool_ = nullptr;
  Gtk::ToolButton* cut_tool_ = nullptr;
  Gtk::ToolButton* copy_tool_ = nullptr;
  Gtk::ToolButton* paste_tool_ = nullptr;
  Gtk::ToolButton* undo_tool_ = nullptr;
  Gtk::ToolButton* redo_tool_ = nullptr;
  Gtk::ToolButton* build_tool_ = nullptr;
  Gtk::Menu* tools_menu_ = nullptr;
  Gtk::MenuItem* open_folder_item_ = nullptr;
  Gtk::MenuItem* close_project_item_ = nullptr;
  Gtk::MenuItem* check_item_ = nullptr;
  Gtk::MenuItem* assemble_item_ = nullptr;
  Gtk::MenuItem* debug_item_ = nullptr;
  Gtk::MenuItem* atari_basic_item_ = nullptr;
  Gtk::MenuItem* mos6502_item_ = nullptr;
  Gtk::MenuItem* action_item_ = nullptr;
  Gtk::MenuItem* m68000_item_ = nullptr;
  Gtk::MenuItem* rmaker_item_ = nullptr;
  Gtk::MenuItem* cbm2_item_ = nullptr;
  Gtk::MenuItem* applesoft_item_ = nullptr;
  Gtk::MenuItem* turbo_item_ = nullptr;
  Gtk::MenuItem* cbm35_item_ = nullptr;
  Gtk::MenuItem* cbm7_item_ = nullptr;
  Gtk::MenuItem* build_item_ = nullptr;
  Gtk::MenuItem* options_item_ = nullptr;
  std::vector<Gtk::MenuItem*> tool_items_;
  std::string project_root_;
  ProjectFile project_;
  std::unique_ptr<Gtk::Dialog> find_dialog_;
  Gtk::Entry* find_entry_ = nullptr;
  Gtk::Entry* replace_entry_ = nullptr;
  Gtk::CheckButton* match_case_ = nullptr;
  std::vector<std::unique_ptr<Buffer>> buffers_;
  Settings settings_;
  sigc::connection place_timer_;
  std::vector<sigc::connection> close_idles_;
  bool placed_ = false;
  bool column_guard_ = false;
  int next_id_ = 1;
};

}  // namespace codeit
