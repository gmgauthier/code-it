/* SPDX-License-Identifier: Unlicense */

#include "main_window.hpp"
#include "about_dialog.hpp"

namespace codeit {
namespace {

const auto kIdle = [] {};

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

  root_.pack_start(menubar_, Gtk::PACK_SHRINK);
  root_.pack_start(toolbar_, Gtk::PACK_SHRINK);
  root_.pack_start(file_split_, Gtk::PACK_EXPAND_WIDGET);
  root_.pack_start(status_rule_, Gtk::PACK_SHRINK);
  root_.pack_start(status_, Gtk::PACK_SHRINK);
  add(root_);
  show_all();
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

  auto* file = Gtk::manage(new Gtk::Menu());
  add_item(*file, "_New", kIdle, false, GDK_KEY_n, ctrl);
  add_item(*file, "_Open…", kIdle, false, GDK_KEY_o, ctrl);
  add_item(*file, "_Save", kIdle, false, GDK_KEY_s, ctrl);
  add_item(*file, "Save _As…", kIdle, false);
  file->append(*Gtk::manage(new Gtk::SeparatorMenuItem()));
  add_item(*file, "_Close", kIdle, false, GDK_KEY_w, ctrl);
  add_item(*file, "E_xit", sigc::mem_fun(*this, &MainWindow::on_quit), true, GDK_KEY_q, ctrl);
  add_menu("_File", *file);

  auto* edit = Gtk::manage(new Gtk::Menu());
  add_item(*edit, "_Undo", kIdle, false, GDK_KEY_z, ctrl);
  auto* redo = add_item(*edit, "_Redo", kIdle, false, GDK_KEY_y, ctrl);
  redo->add_accelerator("activate", accel_, GDK_KEY_z, ctrl | Gdk::SHIFT_MASK, Gtk::ACCEL_VISIBLE);
  edit->append(*Gtk::manage(new Gtk::SeparatorMenuItem()));
  add_item(*edit, "Cu_t", kIdle, false, GDK_KEY_x, ctrl);
  add_item(*edit, "_Copy", kIdle, false, GDK_KEY_c, ctrl);
  add_item(*edit, "_Paste", kIdle, false, GDK_KEY_v, ctrl);
  add_item(*edit, "_Delete", kIdle, false, GDK_KEY_Delete, Gdk::ModifierType(0));
  add_item(*edit, "Select _All", kIdle, false, GDK_KEY_a, ctrl);
  add_menu("_Edit", *edit);

  auto* search = Gtk::manage(new Gtk::Menu());
  add_item(*search, "_Find…", kIdle, false, GDK_KEY_f, ctrl);
  add_item(*search, "_Replace…", kIdle, false, GDK_KEY_h, ctrl);
  add_item(*search, "Find in _Files…", kIdle, false, GDK_KEY_f, ctrl | Gdk::SHIFT_MASK);
  add_item(*search, "_Go to Line…", kIdle, false, GDK_KEY_g, ctrl);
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

void MainWindow::add_tool(const char* icon, const char* tip)
{
  auto* image = Gtk::manage(new Gtk::Image());
  image->set_from_icon_name(icon, Gtk::ICON_SIZE_SMALL_TOOLBAR);
  auto* button = Gtk::manage(new Gtk::ToolButton(*image));
  button->set_tooltip_text(tip);
  button->set_sensitive(false);
  toolbar_.append(*button);
}

void MainWindow::add_separator()
{
  toolbar_.append(*Gtk::manage(new Gtk::SeparatorToolItem()));
}

void MainWindow::build_toolbar()
{
  toolbar_.set_toolbar_style(Gtk::TOOLBAR_ICONS);
  toolbar_.set_icon_size(Gtk::ICON_SIZE_SMALL_TOOLBAR);
  add_tool("document-new", "New");
  add_tool("document-open", "Open");
  add_tool("document-save", "Save");
  add_separator();
  add_tool("edit-cut", "Cut");
  add_tool("edit-copy", "Copy");
  add_tool("edit-paste", "Paste");
  add_separator();
  add_tool("edit-undo", "Undo");
  add_tool("edit-redo", "Redo");
  add_separator();
  add_tool("system-run", "Build");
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

  /* Scintilla replaces this view in M1, when a buffer can be opened. */
  editor_.set_editable(false);
  editor_.set_cursor_visible(false);
  editor_.get_style_context()->add_class("editor");
  auto css = Gtk::CssProvider::create();
  css->load_from_data("textview.editor { font-family: Monospace; }");
  editor_.get_style_context()->add_provider(css, GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  editor_scroll_.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
  editor_scroll_.set_shadow_type(Gtk::SHADOW_IN);
  editor_scroll_.add(editor_);

  utility_.append_page(*blank_page(), "Output");
  utility_.append_page(*blank_page(), "Find");
  utility_.append_page(*blank_page(), "Symbols");
  utility_.append_page(*blank_page(), "Clips");
  utility_.set_size_request(-1, 120);

  file_split_.pack1(file_scroll_, false, false);
  file_split_.pack2(edit_split_, true, false);
  edit_split_.pack1(editor_scroll_, true, false);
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

}  // namespace codeit
