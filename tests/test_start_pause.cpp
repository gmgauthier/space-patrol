/* SPDX-License-Identifier: Unlicense */

#include "playfield.hpp"
#include "check.hpp"

#include <gdk/gdkkeysyms.h>
#include <gtkmm.h>

namespace {

class StartField : public space_patrol::Playfield {
 public:
  void press_f2()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_F2;
    on_key_press_event(&key);
  }

  void press_p()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_p;
    on_key_press_event(&key);
  }
};

}  // namespace

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);

  StartField field;
  CHECK(field.awaiting_start());
  CHECK(field.battle().paused());
  CHECK(field.world().paused());
  CHECK(field.world().location() == space_patrol::World::kVale);
  CHECK(field.battle().raiders_alive() == 5);

  const double frozen_z = field.battle().starfield().mean_z();
  const space_patrol::Vec2 frozen_vale = field.world().body_pos(space_patrol::World::kVale);
  field.tick(0.20);
  CHECK(field.battle().starfield().mean_z() == frozen_z);
  CHECK(field.world().body_pos(space_patrol::World::kVale).x == frozen_vale.x);
  CHECK(field.world().body_pos(space_patrol::World::kVale).y == frozen_vale.y);

  field.press_p();
  CHECK(field.awaiting_start());
  CHECK(field.battle().paused());

  const int width = 840;
  const int height = 640;
  auto surface = Cairo::ImageSurface::create(Cairo::FORMAT_ARGB32, width, height);
  auto cr = Cairo::Context::create(surface);
  field.paint_to(cr, width, height);
  surface->flush();
  const unsigned char* data = surface->get_data();
  const int stride = surface->get_stride();
  int gold = 0;
  const int y0 = static_cast<int>(height * 0.42);
  const int y1 = static_cast<int>(height * 0.52);
  for (int y = y0; y < y1; ++y) {
    for (int x = 220; x < 620; ++x) {
      const unsigned char* px = data + y * stride + x * 4;
      const int b = px[0];
      const int g = px[1];
      const int r = px[2];
      if (r > 200 && g > 160 && g < 230 && b < 120)
        ++gold;
    }
  }
  CHECK(gold > 80);

  field.press_f2();
  CHECK(!field.awaiting_start());
  CHECK(!field.battle().paused());
  CHECK(!field.world().paused());
  field.tick(0.20);
  CHECK(field.battle().starfield().mean_z() != frozen_z);

  field.new_run();
  CHECK(!field.awaiting_start());
  CHECK(!field.battle().paused());

  return suite_test::done("start-pause");
}
