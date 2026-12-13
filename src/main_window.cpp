/* SPDX-License-Identifier: Unlicense */

#include "main_window.hpp"

#include "about_dialog.hpp"
#include "highlight.hpp"

#include <glibmm/miscutils.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

namespace codeit {
namespace {

const auto kIdle = [] {};

std::string canonical_path(const std::string& path)
{
  if (path.empty())
    return {};
  std::error_code ec;
  const auto full = std::filesystem::weakly_canonical(path, ec);
  if (ec)
    return path;
  return full.string();
}

bool read_bytes(const std::string& path, std::string& out)
{
  std::ifstream in(path, std::ios::binary);
  if (!in)
    return false;
  in.seekg(0, std::ios::end);
  const auto n = in.tellg();
  if (n < 0)
    return false;
  in.seekg(0, std::ios::beg);
  std::string bytes(static_cast<std::size_t>(n), '\0');
  if (n > 0)
    in.read(bytes.data(), n);
  if (!in)
    return false;
  out = std::move(bytes);
  return true;
}

bool is_dir(const std::string& path)
{
  std::error_code ec;
  return std::filesystem::is_directory(path, ec);
}

std::string clips_directory()
{
  return Glib::build_filename(Glib::get_user_config_dir(), "code-it", "clips");
}

bool write_bytes(const std::string& path, const std::string& bytes)
{
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out)
    return false;
  if (!bytes.empty())
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  out.close();
  return static_cast<bool>(out);
}

}  // namespace

MainWindow::MainWindow()
{
  set_title("Code-It - Untitled");
  set_default_size(960, 700);
  set_border_width(0);

  accel_ = Gtk::AccelGroup::create();
  add_accel_group(accel_);

  settings_.load();
  if (settings_.have_size)
    resize(settings_.width, settings_.height);

  build_menu();
  build_toolbar();
  build_panes();

  ready_.set_text("Ready");
  ready_.set_margin_start(10);
  ready_.set_margin_top(4);
  ready_.set_margin_bottom(4);
  ready_.set_halign(Gtk::ALIGN_START);
  status_.pack_start(ready_, Gtk::PACK_SHRINK);
  language_label_.set_text("Plain");
  language_label_.set_margin_end(10);
  language_label_.set_margin_top(4);
  language_label_.set_margin_bottom(4);
  language_label_.set_halign(Gtk::ALIGN_END);
  status_.pack_end(language_label_, Gtk::PACK_SHRINK);

  root_.pack_start(menubar_, Gtk::PACK_SHRINK);
  root_.pack_start(toolbar_, Gtk::PACK_SHRINK);
  root_.pack_start(file_split_, Gtk::PACK_EXPAND_WIDGET);
  root_.pack_start(status_rule_, Gtk::PACK_SHRINK);
  root_.pack_start(status_, Gtk::PACK_SHRINK);
  add(root_);
  show_all();
  on_new();
}

Gtk::MenuItem* MainWindow::add_item(Gtk::Menu& menu, const Glib::ustring& label,
                                    const sigc::slot<void()>& slot, bool sensitive, guint key,
                                    Gdk::ModifierType mods)
{
  auto* item = Gtk::manage(new Gtk::MenuItem(label, true));
  item->signal_activate().connect(slot);
  item->set_sensitive(sensitive);
  if (key != 0)
    item->add_accelerator("activate", accel_, key, mods, Gtk::ACCEL_VISIBLE);
  menu.append(*item);
  return item;
}

void MainWindow::build_menu()
{
  auto add_menu = [this](const Glib::ustring& label, Gtk::Menu& menu) {
    auto* top = Gtk::manage(new Gtk::MenuItem(label, true));
    top->set_submenu(menu);
    menubar_.append(*top);
  };
  auto add_check = [](Gtk::Menu& menu, const Glib::ustring& label) {
    auto* item = Gtk::manage(new Gtk::CheckMenuItem(label, true));
    item->set_active(true);
    item->set_sensitive(false);
    menu.append(*item);
  };
  const auto ctrl = Gdk::CONTROL_MASK;

  file_menu_ = Gtk::manage(new Gtk::Menu());
  add_item(*file_menu_, "_New", sigc::mem_fun(*this, &MainWindow::on_new), true, GDK_KEY_n, ctrl);
  add_item(*file_menu_, "_Open…", sigc::mem_fun(*this, &MainWindow::on_open), true, GDK_KEY_o,
           ctrl);
  save_item_ = add_item(*file_menu_, "_Save", sigc::mem_fun(*this, &MainWindow::on_save), true,
                        GDK_KEY_s, ctrl);
  add_item(*file_menu_, "Save _As…", sigc::mem_fun(*this, &MainWindow::on_save_as), true);
  recent_top_ = Gtk::manage(new Gtk::SeparatorMenuItem());
  recent_top_->set_no_show_all(true);
  recent_top_->set_visible(false);
  file_menu_->append(*recent_top_);
  recent_end_ = Gtk::manage(new Gtk::SeparatorMenuItem());
  file_menu_->append(*recent_end_);
  add_item(*file_menu_, "_Close", sigc::mem_fun(*this, &MainWindow::on_close), true, GDK_KEY_w,
           ctrl);
  add_item(*file_menu_, "E_xit", sigc::mem_fun(*this, &MainWindow::on_quit), true, GDK_KEY_q, ctrl);
  add_menu("_File", *file_menu_);
  rebuild_recent();

  auto* edit = Gtk::manage(new Gtk::Menu());
  undo_item_ =
      add_item(*edit, "_Undo", sigc::mem_fun(*this, &MainWindow::on_undo), false, GDK_KEY_z, ctrl);
  redo_item_ =
      add_item(*edit, "_Redo", sigc::mem_fun(*this, &MainWindow::on_redo), false, GDK_KEY_y, ctrl);
  redo_item_->add_accelerator("activate", accel_, GDK_KEY_z, ctrl | Gdk::SHIFT_MASK,
                              Gtk::ACCEL_VISIBLE);
  edit->append(*Gtk::manage(new Gtk::SeparatorMenuItem()));
  cut_item_ =
      add_item(*edit, "Cu_t", sigc::mem_fun(*this, &MainWindow::on_cut), true, GDK_KEY_x, ctrl);
  copy_item_ =
      add_item(*edit, "_Copy", sigc::mem_fun(*this, &MainWindow::on_copy), true, GDK_KEY_c, ctrl);
  paste_item_ =
      add_item(*edit, "_Paste", sigc::mem_fun(*this, &MainWindow::on_paste), true, GDK_KEY_v, ctrl);
  delete_item_ = add_item(*edit, "_Delete", sigc::mem_fun(*this, &MainWindow::on_clear), true,
                          GDK_KEY_Delete, Gdk::ModifierType(0));
  select_all_item_ =
      add_item(*edit, "Select _All", sigc::mem_fun(*this, &MainWindow::on_select_all), true,
               GDK_KEY_a, ctrl);
  edit->append(*Gtk::manage(new Gtk::SeparatorMenuItem()));
  column_item_ = Gtk::manage(new Gtk::CheckMenuItem("_Column Select", true));
  column_item_->set_active(false);
  column_item_->signal_toggled().connect(sigc::mem_fun(*this, &MainWindow::on_column_select));
  edit->append(*column_item_);
  edit->append(*Gtk::manage(new Gtk::SeparatorMenuItem()));
  bookmark_item_ =
      add_item(*edit, "Toggle _Bookmark", sigc::mem_fun(*this, &MainWindow::on_toggle_bookmark),
               true, GDK_KEY_F2, ctrl);
  next_bookmark_item_ =
      add_item(*edit, "_Next Bookmark", sigc::mem_fun(*this, &MainWindow::on_next_bookmark), true,
               GDK_KEY_F2, Gdk::ModifierType(0));
  prev_bookmark_item_ =
      add_item(*edit, "_Previous Bookmark", sigc::mem_fun(*this, &MainWindow::on_previous_bookmark),
               true, GDK_KEY_F2, Gdk::SHIFT_MASK);
  add_menu("_Edit", *edit);

  auto* search = Gtk::manage(new Gtk::Menu());
  find_item_ = add_item(*search, "_Find…", sigc::mem_fun(*this, &MainWindow::on_find), true,
                        GDK_KEY_f, ctrl);
  replace_item_ = add_item(*search, "_Replace…", sigc::mem_fun(*this, &MainWindow::on_replace),
                           true, GDK_KEY_h, ctrl);
  find_in_files_item_ =
      add_item(*search, "Find in _Files…", sigc::mem_fun(*this, &MainWindow::on_find_in_files),
               true, GDK_KEY_f, ctrl | Gdk::SHIFT_MASK);
  goto_item_ = add_item(*search, "_Go to Line…", sigc::mem_fun(*this, &MainWindow::on_goto), true,
                        GDK_KEY_g, ctrl);
  add_menu("_Search", *search);

  auto* view = Gtk::manage(new Gtk::Menu());
  add_check(*view, "_Toolbar");
  add_check(*view, "_File List");
  add_check(*view, "_Utility Panel");
  add_check(*view, "_Status Bar");
  add_menu("_View", *view);

  auto* project = Gtk::manage(new Gtk::Menu());
  add_item(*project, "Open _Folder…", kIdle, false);
  add_item(*project, "_Close Project", kIdle, false);
  add_menu("_Project", *project);

  auto* tools = Gtk::manage(new Gtk::Menu());
  add_item(*tools, "_Build", kIdle, false);
  add_item(*tools, "_Options…", kIdle, false);
  add_menu("_Tools", *tools);

  auto* help = Gtk::manage(new Gtk::Menu());
  add_item(*help, "_About Code-It", sigc::mem_fun(*this, &MainWindow::on_about), true);
  add_menu("_Help", *help);
}

Gtk::ToolButton* MainWindow::add_tool(const char* icon, const char* tip,
                                      const sigc::slot<void()>& slot, bool sensitive)
{
  auto* image = Gtk::manage(new Gtk::Image());
  image->set_from_icon_name(icon, Gtk::ICON_SIZE_SMALL_TOOLBAR);
  auto* button = Gtk::manage(new Gtk::ToolButton(*image));
  button->set_tooltip_text(tip);
  button->signal_clicked().connect(slot);
  button->set_sensitive(sensitive);
  toolbar_.append(*button);
  return button;
}

void MainWindow::add_separator()
{
  toolbar_.append(*Gtk::manage(new Gtk::SeparatorToolItem()));
}

void MainWindow::build_toolbar()
{
  toolbar_.set_toolbar_style(Gtk::TOOLBAR_ICONS);
  toolbar_.set_icon_size(Gtk::ICON_SIZE_SMALL_TOOLBAR);
  add_tool("document-new", "New", sigc::mem_fun(*this, &MainWindow::on_new), true);
  add_tool("document-open", "Open", sigc::mem_fun(*this, &MainWindow::on_open), true);
  save_tool_ = add_tool("document-save", "Save", sigc::mem_fun(*this, &MainWindow::on_save), true);
  add_separator();
  cut_tool_ = add_tool("edit-cut", "Cut", sigc::mem_fun(*this, &MainWindow::on_cut), true);
  copy_tool_ = add_tool("edit-copy", "Copy", sigc::mem_fun(*this, &MainWindow::on_copy), true);
  paste_tool_ = add_tool("edit-paste", "Paste", sigc::mem_fun(*this, &MainWindow::on_paste), true);
  add_separator();
  undo_tool_ = add_tool("edit-undo", "Undo", sigc::mem_fun(*this, &MainWindow::on_undo), false);
  redo_tool_ = add_tool("edit-redo", "Redo", sigc::mem_fun(*this, &MainWindow::on_redo), false);
  add_separator();
  add_tool("system-run", "Build", kIdle, false);
}

Gtk::Widget* MainWindow::blank_page()
{
  auto* scroll = Gtk::manage(new Gtk::ScrolledWindow());
  scroll->set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
  scroll->set_shadow_type(Gtk::SHADOW_IN);
  auto* text = Gtk::manage(new Gtk::TextView());
  text->set_editable(false);
  text->set_cursor_visible(false);
  scroll->add(*text);
  return scroll;
}

void MainWindow::build_panes()
{
  files_ = Gtk::ListStore::create(file_columns_);
  file_list_.set_model(files_);
  file_list_.append_column("Name", file_columns_.name);
  file_list_.set_headers_visible(true);
  file_scroll_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
  file_scroll_.set_shadow_type(Gtk::SHADOW_IN);
  file_scroll_.add(file_list_);
  file_scroll_.set_size_request(160, -1);

  editor_book_.set_scrollable(true);
  editor_book_.set_show_border(false);
  editor_book_.signal_switch_page().connect([this](Gtk::Widget*, guint) { refresh_actions(); });

  utility_.append_page(*blank_page(), "Output");
  hits_ = Gtk::ListStore::create(hit_columns_);
  hit_list_.set_model(hits_);
  hit_list_.append_column("File", hit_columns_.file);
  hit_list_.append_column("Line", hit_columns_.line);
  hit_list_.append_column("Text", hit_columns_.text);
  hit_list_.set_headers_visible(true);
  hit_list_.set_enable_search(false);
  hit_list_.signal_row_activated().connect(
      [this](const Gtk::TreeModel::Path& path, Gtk::TreeViewColumn*) {
        const auto iter = hits_->get_iter(path);
        if (!iter)
          return;
        const Glib::ustring file = (*iter)[hit_columns_.path];
        open_hit(file, (*iter)[hit_columns_.line]);
      });
  auto* find_scroll = Gtk::manage(new Gtk::ScrolledWindow());
  find_scroll->set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
  find_scroll->set_shadow_type(Gtk::SHADOW_IN);
  find_scroll->add(hit_list_);
  utility_.append_page(*find_scroll, "Find");

  symbols_ = Gtk::ListStore::create(symbol_columns_);
  symbol_list_.set_model(symbols_);
  symbol_list_.append_column("Name", symbol_columns_.name);
  symbol_list_.append_column("Kind", symbol_columns_.kind);
  symbol_list_.append_column("Line", symbol_columns_.line);
  symbol_list_.set_headers_visible(true);
  symbol_list_.set_enable_search(false);
  symbol_list_.signal_row_activated().connect(
      [this](const Gtk::TreeModel::Path& path, Gtk::TreeViewColumn*) {
        const auto iter = symbols_->get_iter(path);
        if (!iter)
          return;
        const int line = (*iter)[symbol_columns_.line];
        if (Buffer* buffer = current()) {
          buffer->editor->goto_line(line);
          buffer->editor->focus();
        }
      });
  auto* symbol_scroll = Gtk::manage(new Gtk::ScrolledWindow());
  symbol_scroll->set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
  symbol_scroll->set_shadow_type(Gtk::SHADOW_IN);
  symbol_scroll->add(symbol_list_);
  utility_.append_page(*symbol_scroll, "Symbols");

  clips_ = Gtk::ListStore::create(clip_columns_);
  clip_list_.set_model(clips_);
  clip_list_.append_column("Name", clip_columns_.name);
  clip_list_.set_headers_visible(true);
  clip_list_.set_enable_search(false);
  clip_list_.signal_row_activated().connect(
      [this](const Gtk::TreeModel::Path& path, Gtk::TreeViewColumn*) {
        const auto iter = clips_->get_iter(path);
        if (!iter)
          return;
        const Glib::ustring file = (*iter)[clip_columns_.path];
        std::string body;
        if (!read_clip(file, body)) {
          set_status("That clip is missing.");
          return;
        }
        if (Buffer* buffer = current()) {
          buffer->editor->insert_text(body);
          buffer->editor->focus();
        }
      });
  auto* clip_scroll = Gtk::manage(new Gtk::ScrolledWindow());
  clip_scroll->set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
  clip_scroll->set_shadow_type(Gtk::SHADOW_IN);
  clip_scroll->add(clip_list_);
  utility_.append_page(*clip_scroll, "Clips");
  utility_.signal_switch_page().connect([this](Gtk::Widget*, guint page) {
    if (page == 3)
      refresh_clips();
  });
  refresh_clips();
  utility_.set_size_request(-1, 120);

  file_split_.pack1(file_scroll_, false, false);
  file_split_.pack2(edit_split_, true, false);
  edit_split_.pack1(editor_book_, true, false);
  edit_split_.pack2(utility_, false, false);
}

void MainWindow::place_panes()
{
  file_split_.set_position(220);
  const int height = get_allocated_height();
  if (height > 280)
    edit_split_.set_position(height - 220);
}

void MainWindow::on_map()
{
  Gtk::Window::on_map();
  if (!placed_) {
    placed_ = true;
    place_panes();
  }
  if (Buffer* buffer = current())
    buffer->editor->focus();
}

void MainWindow::remember_size()
{
  int wide = 0;
  int high = 0;
  get_size(wide, high);
  if (wide >= 640 && high >= 480 && wide <= 8000 && high <= 8000) {
    settings_.have_size = true;
    settings_.width = wide;
    settings_.height = high;
  }
}

void MainWindow::save_size()
{
  remember_size();
  settings_.save();
}

bool MainWindow::on_configure_event(GdkEventConfigure* event)
{
  const bool result = Gtk::Window::on_configure_event(event);
  remember_size();
  if (place_timer_.connected())
    place_timer_.disconnect();
  place_timer_ = Glib::signal_timeout().connect(
      [this] {
        settings_.save();
        return false;
      },
      400);
  return result;
}

bool MainWindow::on_delete_event(GdkEventAny* event)
{
  if (!confirm_quit())
    return true;
  if (place_timer_.connected())
    place_timer_.disconnect();
  save_size();
  return Gtk::Window::on_delete_event(event);
}

void MainWindow::on_about()
{
  AboutDialog dialog(*this);
  dialog.run();
}

void MainWindow::on_quit()
{
  close();
}

void MainWindow::on_new()
{
  TextFile file;
  add_buffer(file, "", fresh_name());
}

void MainWindow::on_open()
{
  Gtk::FileChooserDialog dialog(*this, "Open", Gtk::FILE_CHOOSER_ACTION_OPEN);
  dialog.add_button("_Cancel", Gtk::RESPONSE_CANCEL);
  dialog.add_button("_Open", Gtk::RESPONSE_ACCEPT);
  if (!settings_.last_dir.empty() && is_dir(settings_.last_dir))
    dialog.set_current_folder(settings_.last_dir);
  if (dialog.run() != Gtk::RESPONSE_ACCEPT)
    return;
  open_path(dialog.get_filename());
}

void MainWindow::on_save()
{
  Buffer* buffer = current();
  if (buffer == nullptr)
    return;
  if (buffer->path.empty())
    save_as(*buffer);
  else
    write_buffer(*buffer, buffer->path);
}

void MainWindow::on_save_as()
{
  if (Buffer* buffer = current())
    save_as(*buffer);
}

void MainWindow::on_close()
{
  const int page = editor_book_.get_current_page();
  if (page >= 0)
    close_at(page);
}

void MainWindow::on_undo()
{
  if (Buffer* buffer = current())
    buffer->editor->undo();
}

void MainWindow::on_redo()
{
  if (Buffer* buffer = current())
    buffer->editor->redo();
}

void MainWindow::on_cut()
{
  if (Buffer* buffer = current())
    buffer->editor->cut();
}

void MainWindow::on_copy()
{
  if (Buffer* buffer = current())
    buffer->editor->copy();
}

void MainWindow::on_paste()
{
  if (Buffer* buffer = current())
    buffer->editor->paste();
}

void MainWindow::on_clear()
{
  if (Buffer* buffer = current())
    buffer->editor->clear();
}

void MainWindow::on_select_all()
{
  if (Buffer* buffer = current())
    buffer->editor->select_all();
}

void MainWindow::open_path(const std::string& requested)
{
  const std::string path = canonical_path(requested);
  std::error_code ec;
  const bool missing = !std::filesystem::exists(path, ec);
  if (missing) {
    tell("That file is missing.");
    const auto before = settings_.recent.size();
    settings_.forget_file(requested);
    settings_.forget_file(path);
    if (settings_.recent.size() != before) {
      settings_.save();
      rebuild_recent();
    }
    return;
  }
  if (!std::filesystem::is_regular_file(path, ec)) {
    tell("That file could not be read.");
    return;
  }
  for (int i = 0; i < static_cast<int>(buffers_.size()); ++i) {
    if (buffers_[static_cast<std::size_t>(i)]->path == path) {
      editor_book_.set_current_page(i);
      remember(path);
      buffers_[static_cast<std::size_t>(i)]->editor->focus();
      return;
    }
  }
  std::string bytes;
  if (!read_bytes(path, bytes)) {
    tell("That file could not be read.");
    return;
  }
  add_buffer(TextFile::from_bytes(bytes), path, Glib::path_get_basename(path));
  remember(path);
}

void MainWindow::add_buffer(const TextFile& file, const std::string& path, const std::string& name)
{
  auto buffer = std::make_unique<Buffer>();
  buffer->editor = std::make_unique<Editor>();
  buffer->id = next_id_++;
  buffer->path = path;
  buffer->name = name;
  buffer->encoding = file.encoding;
  buffer->ending = file.ending;
  buffer->bom = file.bom;
  Editor* editor = buffer->editor.get();
  const int id = buffer->id;
  editor->set_on_change([this, editor] { on_editor_changed(editor); });
  editor->load(file.text, file.ending);
  buffer->language = language_from_path(path);
  editor->set_language(buffer->language);

  auto* tab = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 0));
  buffer->label = Gtk::manage(new Gtk::Label(name));
  buffer->label->set_margin_start(4);
  buffer->label->set_margin_end(2);
  buffer->label->set_ellipsize(Pango::ELLIPSIZE_END);
  buffer->label->set_max_width_chars(24);
  auto* close = Gtk::manage(new Gtk::Button());
  close->set_relief(Gtk::RELIEF_NONE);
  close->set_focus_on_click(false);
  close->set_tooltip_text("Close");
  close->set_image_from_icon_name("window-close", Gtk::ICON_SIZE_MENU);
  close->signal_clicked().connect([this, id] {
    close_idles_.push_back(Glib::signal_idle().connect([this, id] {
      close_id(id);
      return false;
    }));
  });
  tab->pack_start(*buffer->label, Gtk::PACK_SHRINK);
  tab->pack_start(*close, Gtk::PACK_SHRINK);
  tab->show_all();

  Gtk::Widget& page = editor->widget();
  buffers_.push_back(std::move(buffer));
  editor_book_.append_page(page, *tab);
  page.show();
  editor_book_.set_current_page(static_cast<int>(buffers_.size()) - 1);
  paint(*buffers_.back());
  editor->focus();
  refresh_actions();
}

void MainWindow::close_id(int id)
{
  for (int i = 0; i < static_cast<int>(buffers_.size()); ++i) {
    if (buffers_[static_cast<std::size_t>(i)]->id == id) {
      close_at(i);
      return;
    }
  }
}

void MainWindow::close_at(int index)
{
  if (index < 0 || index >= static_cast<int>(buffers_.size()))
    return;
  editor_book_.set_current_page(index);
  Buffer& buffer = *buffers_[static_cast<std::size_t>(index)];
  if (!confirm_close(buffer))
    return;
  buffer.editor->disconnect();
  editor_book_.remove_page(index);
  buffers_.erase(buffers_.begin() + index);
  if (buffers_.empty())
    on_new();
  else if (Buffer* next = current()) {
    refresh_actions();
    next->editor->focus();
  }
}

bool MainWindow::confirm_close(Buffer& buffer)
{
  if (!buffer.editor->modified())
    return true;
  Gtk::MessageDialog dialog(*this, "Save changes to " + buffer.name + "?", false,
                            Gtk::MESSAGE_QUESTION, Gtk::BUTTONS_NONE, true);
  dialog.set_title("Code-It");
  dialog.add_button("_Save", Gtk::RESPONSE_YES);
  dialog.add_button("Don't Save", Gtk::RESPONSE_NO);
  dialog.add_button("_Cancel", Gtk::RESPONSE_CANCEL);
  dialog.set_default_response(Gtk::RESPONSE_YES);
  const int response = dialog.run();
  if (response == Gtk::RESPONSE_NO)
    return true;
  if (response == Gtk::RESPONSE_YES)
    return save_buffer(buffer);
  return false;
}

bool MainWindow::save_buffer(Buffer& buffer)
{
  if (buffer.path.empty())
    return save_as(buffer);
  return write_buffer(buffer, buffer.path);
}

bool MainWindow::save_as(Buffer& buffer)
{
  Gtk::FileChooserDialog dialog(*this, "Save As", Gtk::FILE_CHOOSER_ACTION_SAVE);
  dialog.add_button("_Cancel", Gtk::RESPONSE_CANCEL);
  dialog.add_button("_Save", Gtk::RESPONSE_ACCEPT);
  dialog.set_do_overwrite_confirmation(true);
  if (!buffer.path.empty()) {
    dialog.set_filename(buffer.path);
  } else {
    if (!settings_.last_dir.empty() && is_dir(settings_.last_dir))
      dialog.set_current_folder(settings_.last_dir);
    dialog.set_current_name(buffer.name);
  }
  if (dialog.run() != Gtk::RESPONSE_ACCEPT)
    return false;
  const std::string chosen = dialog.get_filename();
  if (chosen.empty())
    return false;
  return write_buffer(buffer, chosen);
}

bool MainWindow::write_buffer(Buffer& buffer, const std::string& path)
{
  TextFile file;
  file.text = buffer.editor->text();
  file.encoding = buffer.encoding;
  file.ending = buffer.ending;
  file.bom = buffer.bom;
  std::string bytes;
  if (!file.to_bytes(bytes)) {
    tell("This file is Latin-1, and a character does not fit.");
    return false;
  }
  if (!write_bytes(path, bytes)) {
    tell("That file could not be saved.");
    return false;
  }
  buffer.path = canonical_path(path);
  buffer.name = Glib::path_get_basename(buffer.path);
  buffer.language = language_from_path(buffer.path);
  buffer.editor->set_language(buffer.language);
  buffer.editor->mark_saved();
  remember(buffer.path);
  paint(buffer);
  refresh_actions();
  return true;
}

bool MainWindow::confirm_quit()
{
  for (int i = 0; i < static_cast<int>(buffers_.size()); ++i) {
    if (!buffers_[static_cast<std::size_t>(i)]->editor->modified())
      continue;
    editor_book_.set_current_page(i);
    if (!confirm_close(*buffers_[static_cast<std::size_t>(i)]))
      return false;
  }
  return true;
}

void MainWindow::remember(const std::string& path)
{
  settings_.note_file(path);
  settings_.save();
  rebuild_recent();
}

void MainWindow::rebuild_recent()
{
  if (file_menu_ == nullptr || recent_top_ == nullptr || recent_end_ == nullptr)
    return;
  std::vector<Gtk::Widget*> drop;
  bool between = false;
  for (auto* child : file_menu_->get_children()) {
    if (child == recent_top_) {
      between = true;
      continue;
    }
    if (child == recent_end_)
      break;
    if (between)
      drop.push_back(child);
  }
  for (auto* child : drop)
    file_menu_->remove(*child);

  int pos = 0;
  for (auto* child : file_menu_->get_children()) {
    ++pos;
    if (child == recent_top_)
      break;
  }
  for (const auto& path : settings_.recent) {
    auto* item = Gtk::manage(new Gtk::MenuItem(Glib::path_get_basename(path)));
    item->set_tooltip_text(path);
    item->signal_activate().connect([this, path] { open_path(path); });
    file_menu_->insert(*item, pos);
    item->show();
    ++pos;
  }
  recent_top_->set_visible(!settings_.recent.empty());
}

void MainWindow::paint(Buffer& buffer)
{
  const bool dirty = buffer.editor->modified();
  const std::string shown = buffer.name + (dirty ? "*" : "");
  buffer.label->set_text(shown);
  if (!buffer.path.empty())
    buffer.label->set_tooltip_text(buffer.path);
  if (current() == &buffer)
    set_title("Code-It - " + shown);
}

void MainWindow::refresh_actions()
{
  Buffer* buffer = current();
  const bool have = buffer != nullptr;
  const bool undo = have && buffer->editor->can_undo();
  const bool redo = have && buffer->editor->can_redo();
  if (save_item_ != nullptr)
    save_item_->set_sensitive(have);
  if (save_tool_ != nullptr)
    save_tool_->set_sensitive(have);
  if (undo_item_ != nullptr)
    undo_item_->set_sensitive(undo);
  if (redo_item_ != nullptr)
    redo_item_->set_sensitive(redo);
  if (undo_tool_ != nullptr)
    undo_tool_->set_sensitive(undo);
  if (redo_tool_ != nullptr)
    redo_tool_->set_sensitive(redo);
  if (cut_item_ != nullptr)
    cut_item_->set_sensitive(have);
  if (copy_item_ != nullptr)
    copy_item_->set_sensitive(have);
  if (paste_item_ != nullptr)
    paste_item_->set_sensitive(have);
  if (delete_item_ != nullptr)
    delete_item_->set_sensitive(have);
  if (select_all_item_ != nullptr)
    select_all_item_->set_sensitive(have);
  if (cut_tool_ != nullptr)
    cut_tool_->set_sensitive(have);
  if (copy_tool_ != nullptr)
    copy_tool_->set_sensitive(have);
  if (paste_tool_ != nullptr)
    paste_tool_->set_sensitive(have);
  if (column_item_ != nullptr)
    column_item_->set_sensitive(have);
  if (bookmark_item_ != nullptr)
    bookmark_item_->set_sensitive(have);
  if (next_bookmark_item_ != nullptr)
    next_bookmark_item_->set_sensitive(have);
  if (prev_bookmark_item_ != nullptr)
    prev_bookmark_item_->set_sensitive(have);
  if (find_item_ != nullptr)
    find_item_->set_sensitive(have);
  if (replace_item_ != nullptr)
    replace_item_->set_sensitive(have);
  if (find_in_files_item_ != nullptr)
    find_in_files_item_->set_sensitive(have);
  if (goto_item_ != nullptr)
    goto_item_->set_sensitive(have);
  if (column_item_ != nullptr && have) {
    column_guard_ = true;
    column_item_->set_active(buffer->editor->column_select());
    column_guard_ = false;
  }
  if (have) {
    paint(*buffer);
    language_label_.set_text(language_name(buffer->language));
  } else {
    language_label_.set_text("Plain");
  }
  refresh_symbols();
}

void MainWindow::on_editor_changed(Editor* editor)
{
  for (const auto& buffer : buffers_) {
    if (buffer->editor.get() == editor) {
      paint(*buffer);
      break;
    }
  }
  refresh_actions();
}

void MainWindow::tell(const Glib::ustring& message)
{
  Gtk::MessageDialog dialog(*this, message, false, Gtk::MESSAGE_ERROR, Gtk::BUTTONS_OK, true);
  dialog.set_title("Code-It");
  dialog.run();
}

MainWindow::Buffer* MainWindow::current()
{
  const int page = editor_book_.get_current_page();
  if (page < 0 || page >= static_cast<int>(buffers_.size()))
    return nullptr;
  return buffers_[static_cast<std::size_t>(page)].get();
}

void MainWindow::on_column_select()
{
  if (column_guard_)
    return;
  Buffer* buffer = current();
  if (buffer == nullptr || column_item_ == nullptr)
    return;
  buffer->editor->set_column_select(column_item_->get_active());
}

void MainWindow::on_toggle_bookmark()
{
  if (Buffer* buffer = current())
    buffer->editor->toggle_bookmark();
}

void MainWindow::on_next_bookmark()
{
  if (Buffer* buffer = current())
    buffer->editor->goto_next_bookmark();
}

void MainWindow::on_previous_bookmark()
{
  if (Buffer* buffer = current())
    buffer->editor->goto_previous_bookmark();
}

void MainWindow::on_find()
{
  show_find_dialog(false);
}

void MainWindow::on_replace()
{
  show_find_dialog(true);
}

void MainWindow::ensure_find_dialog()
{
  if (find_dialog_)
    return;
  find_dialog_ = std::make_unique<Gtk::Dialog>("Find", *this, false);
  find_dialog_->set_default_size(420, 160);
  find_dialog_->add_button("Find _Next", kFindNext);
  find_dialog_->add_button("_Replace", kReplaceOne);
  find_dialog_->add_button("Replace _All", kReplaceAll);
  find_dialog_->add_button("_Close", Gtk::RESPONSE_CLOSE);
  find_entry_ = Gtk::manage(new Gtk::Entry());
  replace_entry_ = Gtk::manage(new Gtk::Entry());
  match_case_ = Gtk::manage(new Gtk::CheckButton("Match _case", true));
  find_entry_->set_width_chars(40);
  replace_entry_->set_width_chars(40);
  find_entry_->signal_activate().connect([this] { apply_find(kFindNext); });
  replace_entry_->signal_activate().connect([this] { apply_find(kReplaceOne); });

  auto* grid = Gtk::manage(new Gtk::Grid());
  grid->set_row_spacing(6);
  grid->set_column_spacing(8);
  grid->set_margin_start(8);
  grid->set_margin_end(8);
  grid->set_margin_top(8);
  grid->set_margin_bottom(8);
  grid->attach(*Gtk::manage(new Gtk::Label("Find:", Gtk::ALIGN_START)), 0, 0, 1, 1);
  grid->attach(*find_entry_, 1, 0, 1, 1);
  grid->attach(*Gtk::manage(new Gtk::Label("Replace:", Gtk::ALIGN_START)), 0, 1, 1, 1);
  grid->attach(*replace_entry_, 1, 1, 1, 1);
  grid->attach(*match_case_, 1, 2, 1, 1);
  find_entry_->set_hexpand(true);
  replace_entry_->set_hexpand(true);
  find_dialog_->get_content_area()->add(*grid);
  find_dialog_->signal_response().connect(sigc::mem_fun(*this, &MainWindow::on_find_response));
  find_dialog_->signal_delete_event().connect([this](GdkEventAny*) {
    find_dialog_->hide();
    return true;
  });
}

void MainWindow::show_find_dialog(bool replace)
{
  if (current() == nullptr)
    return;
  ensure_find_dialog();
  find_dialog_->set_title(replace ? "Replace" : "Find");
  find_dialog_->show_all();
  find_dialog_->present();
  if (replace)
    replace_entry_->grab_focus();
  else
    find_entry_->grab_focus();
}

void MainWindow::on_find_response(int response)
{
  if (response == Gtk::RESPONSE_CLOSE || response == Gtk::RESPONSE_DELETE_EVENT ||
      response == Gtk::RESPONSE_CANCEL) {
    if (find_dialog_)
      find_dialog_->hide();
    return;
  }
  apply_find(response);
}

void MainWindow::apply_find(int response)
{
  Buffer* buffer = current();
  if (buffer == nullptr || find_entry_ == nullptr || replace_entry_ == nullptr)
    return;
  const std::string query = find_entry_->get_text();
  if (query.empty()) {
    set_status("Type the text to find.");
    return;
  }
  const bool match = match_case_ != nullptr && match_case_->get_active();
  Editor& editor = *buffer->editor;
  if (response == kFindNext) {
    set_status(editor.find_next(query, match, true) ? "Found." : "Not found.");
    return;
  }
  if (response == kReplaceOne) {
    const int result = editor.replace_one(query, replace_entry_->get_text(), match);
    if (result < 0)
      set_status("Not found.");
    else if (result == 0)
      set_status("Found.");
    else
      set_status("Replaced 1.");
    return;
  }
  if (response == kReplaceAll) {
    const int count = editor.replace_all(query, replace_entry_->get_text(), match);
    set_status("Replaced " + std::to_string(count) + ".");
  }
}

void MainWindow::on_find_in_files()
{
  if (current() == nullptr)
    return;
  Gtk::Dialog dialog("Find in Files", *this, true);
  dialog.add_button("_Cancel", Gtk::RESPONSE_CANCEL);
  dialog.add_button("_Find", Gtk::RESPONSE_ACCEPT);
  dialog.set_default_response(Gtk::RESPONSE_ACCEPT);
  dialog.set_default_size(460, 180);
  auto* query = Gtk::manage(new Gtk::Entry());
  auto* folder = Gtk::manage(new Gtk::Entry());
  auto* match = Gtk::manage(new Gtk::CheckButton("Match _case", true));
  query->set_activates_default(true);
  query->set_width_chars(40);
  folder->set_width_chars(40);
  folder->set_text(suggest_folder());
  auto* grid = Gtk::manage(new Gtk::Grid());
  grid->set_row_spacing(6);
  grid->set_column_spacing(8);
  grid->set_margin_start(8);
  grid->set_margin_end(8);
  grid->set_margin_top(8);
  grid->set_margin_bottom(8);
  grid->attach(*Gtk::manage(new Gtk::Label("Find:", Gtk::ALIGN_START)), 0, 0, 1, 1);
  grid->attach(*query, 1, 0, 1, 1);
  grid->attach(*Gtk::manage(new Gtk::Label("Folder:", Gtk::ALIGN_START)), 0, 1, 1, 1);
  grid->attach(*folder, 1, 1, 1, 1);
  grid->attach(*match, 1, 2, 1, 1);
  query->set_hexpand(true);
  folder->set_hexpand(true);
  dialog.get_content_area()->add(*grid);
  dialog.show_all();
  query->grab_focus();
  if (dialog.run() != Gtk::RESPONSE_ACCEPT)
    return;
  const std::string text = query->get_text();
  if (text.empty()) {
    set_status("Type the text to find.");
    return;
  }
  run_find_in_files(folder->get_text(), text, match->get_active(), 500);
}

void MainWindow::on_goto()
{
  Buffer* buffer = current();
  if (buffer == nullptr)
    return;
  Gtk::Dialog dialog("Go to Line", *this, true);
  dialog.add_button("_Cancel", Gtk::RESPONSE_CANCEL);
  dialog.add_button("_OK", Gtk::RESPONSE_ACCEPT);
  dialog.set_default_response(Gtk::RESPONSE_ACCEPT);
  auto* entry = Gtk::manage(new Gtk::Entry());
  entry->set_activates_default(true);
  entry->set_width_chars(12);
  auto* row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 8));
  row->set_margin_start(8);
  row->set_margin_end(8);
  row->set_margin_top(8);
  row->set_margin_bottom(8);
  row->pack_start(*Gtk::manage(new Gtk::Label("Line:")), Gtk::PACK_SHRINK);
  row->pack_start(*entry, Gtk::PACK_EXPAND_WIDGET);
  dialog.get_content_area()->add(*row);
  dialog.show_all();
  entry->grab_focus();
  if (dialog.run() != Gtk::RESPONSE_ACCEPT)
    return;
  int line = 0;
  const std::string text = entry->get_text();
  bool ok = !text.empty() && text.size() <= 9;
  if (ok) {
    for (char ch : text) {
      if (ch < '0' || ch > '9')
        ok = false;
    }
  }
  if (ok) {
    line = std::stoi(text);
    ok = line >= 1;
  }
  if (!ok || !buffer->editor->goto_line(line)) {
    set_status("There is no such line.");
    return;
  }
  set_status("Ready");
  buffer->editor->focus();
}

void MainWindow::run_find_in_files(const std::string& folder, const std::string& query,
                                   bool match_case, std::size_t limit)
{
  if (query.empty()) {
    set_status("Type the text to find.");
    return;
  }
  std::error_code ec;
  const bool file = std::filesystem::is_regular_file(folder, ec);
  const bool dir = std::filesystem::is_directory(folder, ec);
  if (folder.empty() || (!file && !dir)) {
    set_status("That folder is missing.");
    return;
  }
  const FindStats stats = find_in_files(folder, query, match_case, limit);
  hits_->clear();
  for (const auto& hit : stats.hits) {
    auto row = *(hits_->append());
    row[hit_columns_.file] = Glib::path_get_basename(hit.path);
    row[hit_columns_.line] = hit.line;
    if (g_utf8_validate(hit.text.data(), static_cast<gssize>(hit.text.size()), nullptr))
      row[hit_columns_.text] = hit.text;
    else
      row[hit_columns_.text] = "(not UTF-8)";
    row[hit_columns_.path] = hit.path;
  }
  show_find_page();
  if (stats.capped)
    set_status(std::to_string(stats.hits.size()) + " matches. The rest were left out.");
  else if (stats.hits.empty())
    set_status("No matches.");
  else
    set_status(std::to_string(stats.hits.size()) + " matches.");
}

void MainWindow::open_hit(const std::string& path, int line)
{
  open_path(path);
  if (Buffer* buffer = current()) {
    buffer->editor->goto_line(line);
    buffer->editor->focus();
  }
}

void MainWindow::show_find_page()
{
  if (utility_.get_n_pages() > 1)
    utility_.set_current_page(1);
}

void MainWindow::refresh_symbols()
{
  if (!symbols_)
    return;
  symbols_->clear();
  Buffer* buffer = current();
  if (buffer == nullptr)
    return;
  std::vector<Symbol> found;
  if (!buffer->path.empty() && !buffer->editor->modified())
    found = symbols_from_ctags(buffer->path);
  if (found.empty()) {
    const std::string body = buffer->editor->text();
    found = scan_symbols(buffer->language, body, highlight(buffer->language, body));
  }
  for (const auto& symbol : found) {
    auto row = *symbols_->append();
    row[symbol_columns_.name] = symbol.name;
    row[symbol_columns_.kind] = symbol.kind;
    row[symbol_columns_.line] = symbol.line;
  }
}

void MainWindow::refresh_clips()
{
  if (!clips_)
    return;
  clips_->clear();
  for (const auto& clip : list_clips(clips_directory())) {
    auto row = *clips_->append();
    row[clip_columns_.name] = clip.name;
    row[clip_columns_.path] = clip.path;
  }
}

void MainWindow::set_status(const Glib::ustring& message)
{
  ready_.set_text(message);
}

std::string MainWindow::suggest_folder()
{
  if (Buffer* buffer = current()) {
    if (!buffer->path.empty()) {
      const std::string dir = Glib::path_get_dirname(buffer->path);
      if (!dir.empty() && dir != ".")
        return dir;
    }
  }
  if (!settings_.last_dir.empty())
    return settings_.last_dir;
  return Glib::get_current_dir();
}

std::string MainWindow::fresh_name() const
{
  auto taken = [this](const std::string& name) {
    for (const auto& buffer : buffers_) {
      if (buffer->path.empty() && buffer->name == name)
        return true;
    }
    return false;
  };
  if (!taken("Untitled"))
    return "Untitled";
  for (int i = 2;; ++i) {
    const std::string name = "Untitled " + std::to_string(i);
    if (!taken(name))
      return name;
  }
}

}  // namespace codeit
