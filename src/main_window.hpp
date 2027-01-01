/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "playfield.hpp"
#include "settings.hpp"

#include <gtkmm.h>

namespace space_patrol {

class MainWindow : public Gtk::Window {
 public:
  MainWindow();

 private:
  void load_css();
  void build_menu();
  void on_new();
  void on_pause();
  void on_mute();
  void on_quit();
  void on_rules();
  void on_about();
  bool on_frame();
  bool on_delete_event(GdkEventAny* event) override;
  void apply_geometry();
  void store_settings();

  Gtk::MenuItem* add_item(Gtk::Menu& menu, const Glib::ustring& label,
                          const sigc::slot<void()>& slot, guint key = 0,
                          Gdk::ModifierType mods = Gdk::ModifierType(0));

  Gtk::Box root_{Gtk::ORIENTATION_VERTICAL, 0};
  Gtk::MenuBar menubar_;
  Playfield playfield_;
  Settings settings_;
  Glib::RefPtr<Gtk::AccelGroup> accel_;
  sigc::connection timer_;
  gint64 last_tick_ = 0;
};

}  // namespace space_patrol
