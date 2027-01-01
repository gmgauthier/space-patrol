/* SPDX-License-Identifier: Unlicense */

#include "rules_dialog.hpp"
#include "check.hpp"

#include <gtkmm.h>

namespace {

template <typename T>
T* find_widget(Gtk::Widget& root)
{
  if (auto* match = dynamic_cast<T*>(&root))
    return match;
  auto* container = dynamic_cast<Gtk::Container*>(&root);
  if (container == nullptr)
    return nullptr;
  for (Gtk::Widget* child : container->get_children()) {
    if (child == nullptr)
      continue;
    if (T* found = find_widget<T>(*child))
      return found;
  }
  return nullptr;
}

bool overlaps(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh)
{
  return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

}  // namespace

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);

  Gtk::Window parent;
  parent.set_default_size(840, 640);
  parent.show();

  space_patrol::RulesDialog dialog(parent);
  dialog.show_all();
  while (Gtk::Main::events_pending())
    Gtk::Main::iteration();

  Gtk::ScrolledWindow* scroll = find_widget<Gtk::ScrolledWindow>(dialog);
  Gtk::Button* close = find_widget<Gtk::Button>(dialog);
  CHECK(scroll != nullptr);
  CHECK(close != nullptr);
  CHECK(dialog.get_allocated_width() >= 580);
  CHECK(dialog.get_allocated_height() >= 620);
  CHECK(scroll->get_allocated_height() > 200);
  CHECK(close->get_allocated_height() > 16);

  int sx = 0;
  int sy = 0;
  int cx = 0;
  int cy = 0;
  CHECK(scroll->translate_coordinates(dialog, 0, 0, sx, sy));
  CHECK(close->translate_coordinates(dialog, 0, 0, cx, cy));
  CHECK(!overlaps(sx, sy, scroll->get_allocated_width(), scroll->get_allocated_height(), cx, cy,
                  close->get_allocated_width(), close->get_allocated_height()));
  CHECK(cy >= sy + scroll->get_allocated_height());

  dialog.hide();
  parent.hide();
  return suite_test::done("rules-dialog");
}
