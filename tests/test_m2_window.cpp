/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "highlight.hpp"
#include "main_window.hpp"
#include "minimap.hpp"

#include "Scintilla.h"

#include <gdk/gdk.h>
#include <gtk/gtk.h>

#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

namespace codeit {

class UiProbe {
 public:
  explicit UiProbe(MainWindow& window)
      : window_(window)
  {
  }

  Editor& editor()
  {
    return *window_.current()->editor;
  }
  std::string title() const
  {
    return window_.get_title();
  }
  std::string status() const
  {
    return window_.ready_.get_text();
  }
  LineEnding ending() const
  {
    return window_.current()->ending;
  }
  int utility_page() const
  {
    return window_.utility_.get_current_page();
  }
  int page() const
  {
    return window_.editor_book_.get_current_page();
  }
  int pages() const
  {
    return window_.editor_book_.get_n_pages();
  }
  std::string buffer_name(int index) const
  {
    return window_.buffers_[static_cast<std::size_t>(index)]->name;
  }
  int tab_width_chars(int index) const
  {
    return window_.buffers_[static_cast<std::size_t>(index)]->label->get_width_chars();
  }
  void set_page(int index)
  {
    window_.editor_book_.set_current_page(index);
  }
  void new_file()
  {
    window_.on_new();
  }
  void open_path(const std::string& path)
  {
    window_.open_path(path);
  }
  bool save()
  {
    return window_.save_buffer(*window_.current());
  }
  Gtk::MenuItem* find_item()
  {
    return window_.find_item_;
  }
  Gtk::MenuItem* replace_item()
  {
    return window_.replace_item_;
  }
  Gtk::MenuItem* find_in_files_item()
  {
    return window_.find_in_files_item_;
  }
  Gtk::MenuItem* goto_item()
  {
    return window_.goto_item_;
  }
  Gtk::CheckMenuItem* column_item()
  {
    return window_.column_item_;
  }
  Gtk::MenuItem* bookmark_item()
  {
    return window_.bookmark_item_;
  }
  Gtk::MenuItem* next_bookmark_item()
  {
    return window_.next_bookmark_item_;
  }
  Gtk::MenuItem* prev_bookmark_item()
  {
    return window_.prev_bookmark_item_;
  }
  void set_find(const std::string& text)
  {
    window_.find_entry_->set_text(text);
  }
  void set_replace(const std::string& text)
  {
    window_.replace_entry_->set_text(text);
  }
  void set_match_case(bool on)
  {
    window_.match_case_->set_active(on);
  }
  void find_next()
  {
    window_.find_dialog_->response(MainWindow::kFindNext);
  }
  void replace_one()
  {
    window_.find_dialog_->response(MainWindow::kReplaceOne);
  }
  void replace_all()
  {
    window_.find_dialog_->response(MainWindow::kReplaceAll);
  }
  int hit_count() const
  {
    return static_cast<int>(window_.hits_->children().size());
  }
  int hit_line(int row) const
  {
    return (*window_.hits_->children()[static_cast<std::size_t>(row)])[window_.hit_columns_.line];
  }
  std::string hit_text(int row) const
  {
    const Glib::ustring text =
        (*window_.hits_->children()[static_cast<std::size_t>(row)])[window_.hit_columns_.text];
    return text;
  }
  void activate_hit(int row)
  {
    const auto iter = window_.hits_->children()[static_cast<std::size_t>(row)];
    window_.hit_list_.row_activated(window_.hits_->get_path(iter),
                                    *window_.hit_list_.get_column(0));
  }
  void search_folder(const std::string& folder, const std::string& query, bool match,
                     std::size_t limit)
  {
    window_.run_find_in_files(folder, query, match, limit);
  }
  void check_mnemonics() const
  {
    walk_mnemonics(window_.menubar_, "menu");
  }
  void choose_theme(const char* label)
  {
    Gtk::MenuItem* item = find_item(window_.menubar_, label);
    auto* radio = dynamic_cast<Gtk::RadioMenuItem*>(item);
    CHECK(radio != nullptr);
    if (radio != nullptr)
      radio->set_active(true);
  }
  bool toolbar_visible() const
  {
    return window_.toolbar_.get_visible();
  }
  bool file_list_visible() const
  {
    return window_.file_pane_.get_visible();
  }
  bool file_rows_visible() const
  {
    return window_.file_scroll_.get_visible();
  }
  std::string file_list_label() const
  {
    return window_.file_list_toggle_.get_label();
  }
  int file_list_width() const
  {
    return window_.file_pane_.get_allocated_width();
  }
  void toggle_file_list()
  {
    window_.file_list_toggle_.clicked();
  }
  bool utility_visible() const
  {
    return window_.utility_.get_visible();
  }
  bool status_visible() const
  {
    return window_.status_.get_visible() && window_.status_rule_.get_visible();
  }
  void set_view(const char* label, bool on)
  {
    auto* item = dynamic_cast<Gtk::CheckMenuItem*>(find_item(window_.menubar_, label));
    CHECK(item != nullptr && item->get_sensitive());
    if (item != nullptr)
      item->set_active(on);
  }
  bool radio_active(const char* label) const
  {
    auto* radio = dynamic_cast<Gtk::RadioMenuItem*>(find_item(window_.menubar_, label));
    return radio != nullptr && radio->get_active();
  }
  void show_menu(const char* label)
  {
    Gtk::MenuItem* item = find_item(window_.menubar_, label);
    CHECK(item != nullptr);
    if (item == nullptr)
      return;
    if (Gtk::Menu* sub = item->get_submenu())
      sub->show_all();
  }

 private:
  static Gtk::MenuItem* find_item(Gtk::MenuShell& shell, const char* label)
  {
    for (auto* child : shell.get_children()) {
      auto* item = dynamic_cast<Gtk::MenuItem*>(child);
      if (item == nullptr)
        continue;
      if (item->get_label() == label)
        return item;
      if (Gtk::Menu* sub = item->get_submenu()) {
        if (Gtk::MenuItem* found = find_item(*sub, label))
          return found;
      }
    }
    return nullptr;
  }

  static bool mnemonic_of(const Glib::ustring& label, gunichar& key)
  {
    const std::string bytes = label;
    const auto mark = bytes.find('_');
    if (mark == std::string::npos || mark + 1 >= bytes.size())
      return false;
    const unsigned char ch = static_cast<unsigned char>(bytes[mark + 1]);
    if (ch >= 'A' && ch <= 'Z')
      key = static_cast<gunichar>(ch - 'A' + 'a');
    else if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
      key = ch;
    else
      return false;
    return true;
  }

  void walk_mnemonics(Gtk::MenuShell& shell, const std::string& path) const
  {
    std::map<gunichar, std::string> seen;
    for (auto* child : shell.get_children()) {
      auto* item = dynamic_cast<Gtk::MenuItem*>(child);
      if (item == nullptr)
        continue;
      gunichar key = 0;
      if (mnemonic_of(item->get_label(), key)) {
        const auto found = seen.find(key);
        if (found != seen.end()) {
          std::cerr << path << " mnemonic collides: " << found->second << " and "
                    << item->get_label() << "\n";
          CHECK(false);
        } else {
          seen.emplace(key, std::string(item->get_label()));
        }
      }
      if (Gtk::Menu* sub = item->get_submenu())
        walk_mnemonics(*sub, item->get_label());
    }
  }

  MainWindow& window_;
};

}  // namespace codeit

namespace {

void flush()
{
  while (gtk_events_pending())
    gtk_main_iteration_do(FALSE);
}

void pump(int milliseconds)
{
  const gint64 start = g_get_monotonic_time();
  const gint64 budget = static_cast<gint64>(milliseconds) * 1000;
  while (g_get_monotonic_time() - start < budget)
    gtk_main_iteration_do(TRUE);
}

void set_text(codeit::Editor& editor, const std::string& text)
{
  editor.select_all();
  editor.insert_text(text);
}

void expect_text(const std::string& got, const std::string& want, const char* what)
{
  if (got != want)
    std::cerr << what << " got [" << got << "] want [" << want << "]\n";
  CHECK(got == want);
}

void collect_entries(Gtk::Widget* widget, std::vector<Gtk::Entry*>& entries)
{
  if (widget == nullptr)
    return;
  if (auto* entry = dynamic_cast<Gtk::Entry*>(widget))
    entries.push_back(entry);
  if (auto* container = dynamic_cast<Gtk::Container*>(widget)) {
    for (auto* child : container->get_children())
      collect_entries(child, entries);
  }
}

void fill_find_in_files(Gtk::Dialog& dialog, const std::string& query, const std::string& folder)
{
  std::vector<Gtk::Entry*> entries;
  collect_entries(dialog.get_content_area(), entries);
  Gtk::Entry* query_entry = nullptr;
  Gtk::Entry* folder_entry = nullptr;
  for (auto* entry : entries) {
    if (entry->get_text().empty())
      query_entry = entry;
    else
      folder_entry = entry;
  }
  CHECK(query_entry != nullptr);
  CHECK(folder_entry != nullptr);
  if (query_entry != nullptr)
    query_entry->set_text(query);
  if (folder_entry != nullptr)
    folder_entry->set_text(folder);
  dialog.response(Gtk::RESPONSE_ACCEPT);
}

void with_modal(Gtk::MenuItem& item, const char* title,
                const std::function<void(Gtk::Dialog&)>& fill)
{
  bool ran = false;
  sigc::connection idle;
  sigc::connection timeout;
  idle = Glib::signal_idle().connect([&] {
    for (auto* top : Gtk::Window::list_toplevels()) {
      auto* dialog = dynamic_cast<Gtk::Dialog*>(top);
      if (dialog == nullptr || !dialog->get_visible() || !dialog->get_modal())
        continue;
      if (dialog->get_title() != title)
        continue;
      if (ran)
        return false;
      ran = true;
      fill(*dialog);
      return false;
    }
    return true;
  });
  timeout = Glib::signal_timeout().connect(
      [&] {
        for (auto* top : Gtk::Window::list_toplevels()) {
          auto* dialog = dynamic_cast<Gtk::Dialog*>(top);
          if (dialog != nullptr && dialog->get_visible() && dialog->get_modal())
            dialog->response(Gtk::RESPONSE_CANCEL);
        }
        return false;
      },
      2000);
  item.activate();
  idle.disconnect();
  timeout.disconnect();
  CHECK(ran);
}

std::string read_bytes(const std::filesystem::path& path)
{
  std::ifstream in(path, std::ios::binary);
  std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  return bytes;
}

}  // namespace

int main(int argc, char** argv)
{
  char tmpl[] = "/tmp/code-it-m2-XXXXXX";
  char* dir = mkdtemp(tmpl);
  if (dir == nullptr)
    return 1;
  const std::filesystem::path root(dir);
  setenv("XDG_CONFIG_HOME", dir, 1);
  setenv("XDG_RUNTIME_DIR", dir, 1);
  setenv("GDK_BACKEND", "x11", 1);
  setenv("NO_AT_BRIDGE", "1", 1);

  Gtk::Main kit(argc, argv);
  auto window = std::make_unique<codeit::MainWindow>();
  codeit::UiProbe probe(*window);
  flush();
  probe.check_mnemonics();

  probe.set_view("_Toolbar", true);
  probe.set_view("_File List", true);
  probe.set_view("_Utility Panel", true);
  probe.set_view("_Status Bar", true);
  CHECK(probe.toolbar_visible());
  CHECK(probe.file_list_visible());
  CHECK(probe.utility_visible());
  CHECK(probe.status_visible());
  probe.set_view("_Toolbar", false);
  flush();
  CHECK(!probe.toolbar_visible());
  CHECK(probe.file_list_visible());
  CHECK(probe.utility_visible());
  CHECK(probe.status_visible());
  probe.set_view("_Toolbar", true);
  probe.set_view("_File List", false);
  flush();
  CHECK(probe.toolbar_visible());
  CHECK(!probe.file_list_visible());
  probe.set_view("_File List", true);
  probe.set_view("_Utility Panel", false);
  flush();
  CHECK(probe.file_list_visible());
  CHECK(!probe.utility_visible());
  CHECK(probe.status_visible());
  probe.set_view("_Utility Panel", true);
  probe.set_view("_Status Bar", false);
  flush();
  CHECK(probe.utility_visible());
  CHECK(!probe.status_visible());
  probe.set_view("_Status Bar", true);
  flush();
  CHECK(probe.toolbar_visible());
  CHECK(probe.file_list_visible());
  CHECK(probe.utility_visible());
  CHECK(probe.status_visible());
  CHECK(!probe.file_rows_visible());
  expect_text(probe.file_list_label(), "▸", "file list collapsed");
  pump(50);
  const int collapsed = probe.file_list_width();
  CHECK(collapsed >= 6);
  CHECK(collapsed <= 24);
  probe.toggle_file_list();
  flush();
  pump(50);
  CHECK(probe.file_rows_visible());
  expect_text(probe.file_list_label(), "▾ Name", "file list expanded");
  CHECK(probe.file_list_width() > collapsed);
  probe.toggle_file_list();
  flush();
  pump(50);
  CHECK(probe.file_list_visible());
  CHECK(!probe.file_rows_visible());
  expect_text(probe.file_list_label(), "▸", "file list collapsed again");
  CHECK(probe.file_list_width() <= 24);

  expect_text(probe.title(), "Code-It - Untitled", "title");
  CHECK(probe.editor().margin_width(0) > 0);
  CHECK(probe.editor().margin_width(1) > 0);
  CHECK(probe.editor().margin_type(1) == SC_MARGIN_NUMBER);
  CHECK(probe.editor().margin_type(2) == SC_MARGIN_TEXT);
  CHECK(probe.editor().margin_width(2) > 0);
  CHECK(probe.editor().margin_width(3) == 0);
  CHECK(probe.editor().margin_width(4) == 0);
  CHECK(probe.editor().edge_column() == 80);
  CHECK(probe.editor().edge_mode() == EDGE_LINE);

  const int chrome = probe.editor().style_back(STYLE_LINENUMBER);
  CHECK(probe.editor().style_fore(codeit::kStyleKeyword) == 0x800000);
  CHECK(probe.editor().style_back(codeit::kStyleDefault) == 0xFFFFFF);
  CHECK(probe.editor().style_fore(codeit::kMinimapStyle) == 0x404040);
  CHECK(probe.editor().style_back(codeit::kMinimapStyle) == 0xE0E0E0);
  CHECK(probe.editor().caret_fore() == 0);
  CHECK(probe.editor().edge_colour() == 0xC0C0C0);
  probe.choose_theme("_Warm");
  CHECK(probe.editor().style_back(codeit::kStyleDefault) == 0xE6F0F4);
  CHECK(probe.editor().style_fore(codeit::kStyleKeyword) == 0x142878);
  CHECK(probe.editor().style_back(STYLE_LINENUMBER) == 0xD0DEE4);
  probe.choose_theme("P_hosphor");
  CHECK(probe.editor().style_back(codeit::kStyleDefault) == 0x000800);
  CHECK(probe.editor().style_fore(codeit::kStyleKeyword) == 0xB4FFB4);
  CHECK(probe.editor().style_back(STYLE_LINENUMBER) == 0x000400);
  CHECK(probe.editor().caret_fore() == 0xB4FFB4);
  CHECK(probe.editor().edge_colour() == 0x003C00);
  const int phosphor_page = probe.page();
  probe.new_file();
  const int born = probe.page();
  CHECK(born != phosphor_page);
  CHECK(probe.editor().style_back(codeit::kStyleDefault) == 0x000800);
  probe.set_page(phosphor_page);
  CHECK(probe.editor().style_back(codeit::kStyleDefault) == 0x000800);
  const auto ini = root / "code-it" / "code-it.ini";
  CHECK(read_bytes(ini).find("theme=Phosphor") != std::string::npos);
  CHECK(probe.radio_active("P_hosphor"));
  CHECK(!probe.radio_active("_Paper"));
  pump(700);
  CHECK(probe.radio_active("P_hosphor"));
  CHECK(!probe.radio_active("_Paper"));
  CHECK(probe.editor().style_back(codeit::kStyleDefault) == 0x000800);
  CHECK(read_bytes(ini).find("theme=Phosphor") != std::string::npos);
  probe.choose_theme("_Paper");
  CHECK(probe.editor().style_back(codeit::kStyleDefault) == 0xFFFFFF);
  CHECK(probe.editor().style_fore(codeit::kStyleKeyword) == 0x800000);
  CHECK(probe.editor().style_back(STYLE_LINENUMBER) == chrome);
  CHECK(probe.editor().caret_fore() == 0);
  CHECK(probe.editor().edge_colour() == 0xC0C0C0);
  probe.set_page(born);
  CHECK(probe.editor().style_back(codeit::kStyleDefault) == 0xFFFFFF);
  probe.set_page(phosphor_page);
  CHECK(read_bytes(ini).find("theme=") == std::string::npos);

  probe.editor().insert_text("x");
  expect_text(probe.title(), "Code-It - Untitled*", "dirty");
  probe.editor().undo();
  expect_text(probe.title(), "Code-It - Untitled", "clean");

  set_text(probe.editor(), "a\nb\nc");
  with_modal(*probe.goto_item(), "Go to Line", [](Gtk::Dialog& dialog) {
    std::vector<Gtk::Entry*> entries;
    collect_entries(dialog.get_content_area(), entries);
    CHECK(entries.size() == 1);
    entries[0]->set_text("3");
    dialog.response(Gtk::RESPONSE_ACCEPT);
  });
  CHECK(probe.editor().current_line() == 3);
  expect_text(probe.status(), "Ready", "goto");
  with_modal(*probe.goto_item(), "Go to Line", [](Gtk::Dialog& dialog) {
    std::vector<Gtk::Entry*> entries;
    collect_entries(dialog.get_content_area(), entries);
    entries[0]->set_text("0");
    dialog.response(Gtk::RESPONSE_ACCEPT);
  });
  CHECK(probe.editor().current_line() == 3);
  expect_text(probe.status(), "There is no such line.", "goto zero");
  with_modal(*probe.goto_item(), "Go to Line", [](Gtk::Dialog& dialog) {
    std::vector<Gtk::Entry*> entries;
    collect_entries(dialog.get_content_area(), entries);
    entries[0]->set_text("9999");
    dialog.response(Gtk::RESPONSE_ACCEPT);
  });
  CHECK(probe.editor().current_line() == 3);
  expect_text(probe.status(), "There is no such line.", "goto range");

  set_text(probe.editor(), "one two one");
  probe.find_item()->activate();
  flush();
  probe.set_find("one");
  probe.find_next();
  expect_text(probe.editor().selection_text(), "one", "find");
  CHECK(probe.editor().selection_start() == 0);
  expect_text(probe.status(), "Found.", "found");
  probe.find_next();
  CHECK(probe.editor().selection_start() == 8);
  probe.find_next();
  CHECK(probe.editor().selection_start() == 0);
  probe.set_find("zzz");
  probe.find_next();
  expect_text(probe.status(), "Not found.", "miss");
  CHECK(probe.editor().selection_start() == 0);
  probe.set_find("");
  probe.find_next();
  expect_text(probe.status(), "Type the text to find.", "empty find");

  set_text(probe.editor(), "One");
  probe.set_find("one");
  probe.set_match_case(false);
  probe.find_next();
  expect_text(probe.editor().selection_text(), "One", "fold");
  probe.set_match_case(true);
  probe.set_find("one");
  probe.find_next();
  expect_text(probe.status(), "Not found.", "case");
  probe.set_match_case(false);

  set_text(probe.editor(), "cat cat");
  probe.replace_item()->activate();
  flush();
  probe.set_find("cat");
  probe.set_replace("dog");
  probe.find_next();
  expect_text(probe.editor().selection_text(), "cat", "replace select");
  probe.replace_one();
  expect_text(probe.editor().text(), "dog cat", "replace one");
  expect_text(probe.status(), "Replaced 1.", "replace status");
  expect_text(probe.editor().selection_text(), "cat", "replace next");

  set_text(probe.editor(), "a-a-a");
  probe.set_find("a");
  probe.set_replace("b");
  probe.replace_all();
  expect_text(probe.editor().text(), "b-b-b", "replace all");
  expect_text(probe.status(), "Replaced 3.", "replace count");
  probe.editor().undo();
  expect_text(probe.editor().text(), "a-a-a", "undo replace");

  set_text(probe.editor(), "abcd\nefgh\nijkl");
  probe.column_item()->set_active(true);
  CHECK(probe.editor().column_select());
  probe.editor().set_selection(1, 12);
  const std::string rect = probe.editor().selection_text();
  const int slices = probe.editor().selection_count();
  if (rect != "b\nf\nj\n" || slices != 3)
    std::cerr << "rectangle [" << rect << "] slices " << slices << "\n";
  expect_text(rect, "b\nf\nj\n", "column");
  CHECK(slices == 3);
  const int first = probe.page();
  probe.new_file();
  CHECK(!probe.editor().column_select());
  CHECK(!probe.column_item()->get_active());
  probe.set_page(first);
  CHECK(probe.editor().column_select());
  CHECK(probe.column_item()->get_active());
  probe.column_item()->set_active(false);
  probe.editor().set_selection(1, 12);
  expect_text(probe.editor().selection_text(), "bcd\nefgh\nij", "stream");

  set_text(probe.editor(), "(\n)");
  CHECK(probe.editor().goto_line(1));
  CHECK(probe.editor().brace_here() == 0);
  CHECK(probe.editor().brace_match() == 2);
  set_text(probe.editor(), "(");
  CHECK(probe.editor().goto_line(1));
  CHECK(probe.editor().brace_here() == 0);
  CHECK(probe.editor().brace_match() == -1);

  set_text(probe.editor(), "a\nb\nc\nd\ne\n");
  CHECK(probe.editor().goto_line(2));
  probe.bookmark_item()->activate();
  CHECK(probe.editor().bookmark_on_line(2));
  CHECK(probe.editor().goto_line(4));
  probe.bookmark_item()->activate();
  CHECK(probe.editor().bookmark_on_line(4));
  CHECK(probe.editor().goto_line(1));
  probe.next_bookmark_item()->activate();
  CHECK(probe.editor().current_line() == 2);
  probe.next_bookmark_item()->activate();
  CHECK(probe.editor().current_line() == 4);
  probe.next_bookmark_item()->activate();
  CHECK(probe.editor().current_line() == 2);
  probe.prev_bookmark_item()->activate();
  CHECK(probe.editor().current_line() == 4);

  const auto cafe = root / "cafe.txt";
  const std::string latin = std::string("caf") + "\xE9" + "\r\nline\r\n";
  {
    std::ofstream out(cafe, std::ios::binary);
    out.write(latin.data(), static_cast<std::streamsize>(latin.size()));
  }
  probe.open_path(cafe.string());
  expect_text(probe.editor().text(), std::string("caf") + "\xC3\xA9" + "\r\nline\r\n", "latin");
  CHECK(probe.ending() == codeit::LineEnding::Crlf);
  CHECK(probe.save());
  expect_text(read_bytes(cafe), latin, "latin bytes");
  expect_text(probe.title(), "Code-It - cafe.txt", "latin title");

  const auto files = root / "files";
  std::filesystem::create_directories(files);
  {
    std::ofstream(files / "a.txt") << "alpha\nbeta\n";
    std::ofstream(files / "b.txt") << "beta\ngamma\n";
  }
  with_modal(*probe.find_in_files_item(), "Find in Files",
             [&](Gtk::Dialog& dialog) { fill_find_in_files(dialog, "beta", files.string()); });
  expect_text(probe.status(), "2 matches.", "hits");
  CHECK(probe.utility_page() == 1);
  CHECK(probe.hit_count() == 2);
  CHECK(probe.hit_line(0) == 2);
  expect_text(probe.hit_text(0), "beta", "hit text");
  probe.activate_hit(0);
  CHECK(probe.editor().current_line() == 2);
  expect_text(probe.title(), "Code-It - a.txt", "hit title");

  with_modal(*probe.find_in_files_item(), "Find in Files", [](Gtk::Dialog& dialog) {
    fill_find_in_files(dialog, "beta", "/tmp/code-it-no-such-folder");
  });
  expect_text(probe.status(), "That folder is missing.", "missing folder");

  {
    std::ofstream(files / "c.txt") << "needle\n";
    std::ofstream(files / "d.txt") << "needle\n";
    std::ofstream(files / "e.txt") << "needle\n";
  }
  probe.search_folder(files.string(), "needle", true, 2);
  expect_text(probe.status(), "2 matches. The rest were left out.", "capped");
  CHECK(probe.hit_count() == 2);

  flush();
  window.reset();
  {
    std::ofstream(ini) << "[code-it]\ntheme=Phosphor\n";
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe again(*window);
    flush();
    CHECK(again.editor().style_back(codeit::kStyleDefault) == 0x000800);
    CHECK(again.radio_active("P_hosphor"));
    CHECK(!again.radio_active("_Paper"));
    again.show_menu("The_me");
    flush();
    pump(700);
    CHECK(again.radio_active("P_hosphor"));
    CHECK(again.editor().style_back(codeit::kStyleDefault) == 0x000800);
    const std::string saved = read_bytes(ini);
    if (saved.find("theme=Phosphor") == std::string::npos)
      std::cerr << "theme ini lost:\n" << saved << "\n";
    CHECK(saved.find("theme=Phosphor") != std::string::npos);
  }
  window.reset();
  {
    std::ofstream(ini) << "[code-it]\nwindow-width=960\nwindow-height=700\n";
    std::ofstream(ini.string() + ".theme") << "Phosphor\n";
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe restored(*window);
    flush();
    CHECK(restored.editor().style_back(codeit::kStyleDefault) == 0x000800);
    CHECK(restored.radio_active("P_hosphor"));
    CHECK(!restored.radio_active("_Paper"));
  }

  window.reset();
  const auto sample = root / "hello.txt";
  std::ofstream(sample) << "hi\n";
  {
    std::ofstream(ini) << "[code-it]\nopen=" << sample.string() << "\n";
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe opened(*window);
    flush();
    expect_text(opened.title(), "Code-It - hello.txt", "restored file");
    CHECK(opened.tab_width_chars(0) == static_cast<int>(std::string("hello.txt").size()));
    CHECK(opened.file_rows_visible());
  }
  window.reset();
  {
    std::ofstream(ini) << "[code-it]\nopen=None\n";
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe closed(*window);
    flush();
    expect_text(closed.title(), "Code-It - Untitled", "nothing open");
    CHECK(!closed.file_rows_visible());
  }
  window.reset();
  {
    std::ofstream(ini) << "[code-it]\nwindow-width=960\nwindow-height=700\n";
    std::ofstream(ini.string() + ".open") << sample.string() << "\n";
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe sided(*window);
    flush();
    expect_text(sided.title(), "Code-It - hello.txt", "restored from the copy");
    CHECK(sided.file_rows_visible());
  }
  window.reset();
  const auto other = root / "other.txt";
  std::ofstream(other) << "yo\n";
  {
    std::ofstream(ini) << "[code-it]\nopen=" << sample.string() << ";" << other.string()
                       << ";\nopen-current=" << sample.string() << "\n";
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe both(*window);
    flush();
    CHECK(both.pages() == 2);
    expect_text(both.buffer_name(0), "hello.txt", "first file");
    expect_text(both.buffer_name(1), "other.txt", "second file");
    expect_text(both.title(), "Code-It - hello.txt", "selected file");
  }
  window.reset();
  {
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe live(*window);
    flush();
    live.open_path(sample.string());
    live.open_path(other.string());
    flush();
    CHECK(live.pages() == 2);
  }
  window.reset();
  {
    window = std::make_unique<codeit::MainWindow>();
    codeit::UiProbe again(*window);
    flush();
    CHECK(again.pages() == 2);
    expect_text(again.buffer_name(0), "hello.txt", "kept first file");
    expect_text(again.buffer_name(1), "other.txt", "kept second file");
    expect_text(again.title(), "Code-It - other.txt", "kept the selected file");
  }

  const int result = suite_test::done("m2-window");
  window.reset();
  std::filesystem::remove_all(root);
  return result;
}
