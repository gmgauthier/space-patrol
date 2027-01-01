/* SPDX-License-Identifier: Unlicense */

#include "main_window.hpp"
#include "about_dialog.hpp"
#include "paths.hpp"
#include "rules_dialog.hpp"
#include "settings.hpp"

#include <glib.h>

#include <algorithm>
#include <iostream>

namespace space_patrol {

MainWindow::MainWindow()
{
  set_title("Space Patrol");
  settings_.load();
  apply_geometry();
  set_border_width(0);
  get_style_context()->add_class("space-patrol-window");

  accel_ = Gtk::AccelGroup::create();
  add_accel_group(accel_);

  playfield_.set_high_score(settings_.high_score);
  playfield_.set_muted(settings_.muted);
  playfield_.enable_sound();

  load_css();
  build_menu();

  root_.pack_start(menubar_, Gtk::PACK_SHRINK);
  root_.pack_start(playfield_, Gtk::PACK_EXPAND_WIDGET);
  add(root_);

  playfield_.signal_changed().connect([this]() {
    if (settings_.muted != playfield_.muted())
      store_settings();
  });

  show_all();
  if (settings_.have_position)
    move(settings_.x, settings_.y);
  playfield_.grab_focus();
  last_tick_ = g_get_monotonic_time();
  timer_ = Glib::signal_timeout().connect(sigc::mem_fun(*this, &MainWindow::on_frame), 33);
}

void MainWindow::load_css()
{
  const std::string css_path = find_data_file("skin/lcos/lcos.css");
  if (css_path.empty()) {
    std::cerr << "space-patrol: lcos.css not found\n";
    return;
  }
  try {
    auto css = Gtk::CssProvider::create();
    css->load_from_path(css_path);
    Gtk::StyleContext::add_provider_for_screen(Gdk::Screen::get_default(), css,
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  } catch (const Glib::Error& e) {
    std::cerr << "space-patrol: CSS: " << e.what() << "\n";
  }
}

Gtk::MenuItem* MainWindow::add_item(Gtk::Menu& menu, const Glib::ustring& label,
                                    const sigc::slot<void()>& slot, guint key,
                                    Gdk::ModifierType mods)
{
  auto* item = Gtk::manage(new Gtk::MenuItem(label, true));
  item->signal_activate().connect(slot);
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

  auto* game = Gtk::manage(new Gtk::Menu());
  add_item(*game, "_New", sigc::mem_fun(*this, &MainWindow::on_new), GDK_KEY_F2,
           Gdk::ModifierType(0));
  add_item(*game, "_Pause", sigc::mem_fun(*this, &MainWindow::on_pause));
  add_item(*game, "_Mute", sigc::mem_fun(*this, &MainWindow::on_mute));
  game->append(*Gtk::manage(new Gtk::SeparatorMenuItem()));
  add_item(*game, "E_xit", sigc::mem_fun(*this, &MainWindow::on_quit));
  add_menu("_Game", *game);

  auto* help = Gtk::manage(new Gtk::Menu());
  add_item(*help, "_Rules…", sigc::mem_fun(*this, &MainWindow::on_rules), GDK_KEY_F1,
           Gdk::ModifierType(0));
  add_item(*help, "_About Space Patrol", sigc::mem_fun(*this, &MainWindow::on_about));
  add_menu("_Help", *help);
}

void MainWindow::on_new()
{
  playfield_.new_run();
}

void MainWindow::on_pause()
{
  playfield_.toggle_pause();
  playfield_.grab_focus();
}

void MainWindow::on_mute()
{
  playfield_.toggle_mute();
  playfield_.grab_focus();
}

void MainWindow::on_quit()
{
  close();
}

void MainWindow::on_rules()
{
  RulesDialog dialog(*this);
  dialog.run();
  playfield_.grab_focus();
}

void MainWindow::on_about()
{
  AboutDialog dialog(*this);
  dialog.run();
  playfield_.grab_focus();
}

bool MainWindow::on_frame()
{
  const gint64 now = g_get_monotonic_time();
  const double dt = std::min(0.05, (now - last_tick_) / 1000000.0);
  last_tick_ = now;
  playfield_.tick(dt);
  if (playfield_.consume_high_score_changed())
    store_settings();
  return true;
}

bool MainWindow::on_delete_event(GdkEventAny* event)
{
  if (timer_.connected())
    timer_.disconnect();
  store_settings();
  return Gtk::Window::on_delete_event(event);
}

void MainWindow::apply_geometry()
{
  if (settings_.have_size)
    set_default_size(settings_.width, settings_.height);
  else
    set_default_size(840, 640);
}

void MainWindow::store_settings()
{
  settings_.high_score = playfield_.high_score();
  settings_.muted = playfield_.muted();
  int width = 0;
  int height = 0;
  get_size(width, height);
  if (width >= 480 && height >= 360) {
    settings_.have_size = true;
    settings_.width = width;
    settings_.height = height;
  }
  int x = 0;
  int y = 0;
  get_position(x, y);
  settings_.have_position = true;
  settings_.x = x;
  settings_.y = y;
  settings_.save();
}

}  // namespace space_patrol
