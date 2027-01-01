/* SPDX-License-Identifier: Unlicense */

#include "playfield.hpp"
#include "check.hpp"

#include <gtkmm.h>

#include <cmath>

namespace {

int count_hull_fill(const Cairo::RefPtr<Cairo::ImageSurface>& surface, int height)
{
  surface->flush();
  const unsigned char* data = surface->get_data();
  const int stride = surface->get_stride();
  int count = 0;
  const int y0 = height - 24;
  const int y1 = height - 14;
  for (int y = y0; y < y1; ++y) {
    for (int x = 186; x < 258; ++x) {
      const unsigned char* px = data + y * stride + x * 4;
      const int b = px[0];
      const int g = px[1];
      const int r = px[2];
      if (r > 160 && g > 90 && g < 180 && b < 90)
        ++count;
    }
  }
  return count;
}

}  // namespace

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);

  space_patrol::Playfield field;
  field.new_run();
  CHECK(field.world().hull() == space_patrol::World::kMaxHull);

  const int width = 840;
  const int height = 600;
  auto surface = Cairo::ImageSurface::create(Cairo::FORMAT_ARGB32, width, height);
  auto cr = Cairo::Context::create(surface);
  field.paint_to(cr, width, height);
  const int full = count_hull_fill(surface, height);
  CHECK(full > 400);

  field.world().set_shields(false);
  field.world().set_hull(50.0);
  field.paint_to(cr, width, height);
  const int half = count_hull_fill(surface, height);
  CHECK(half > 150);
  CHECK(half < full - 150);

  field.world().note_hit();
  CHECK(field.world().hull() < 50.0);
  field.paint_to(cr, width, height);
  const int after_hit = count_hull_fill(surface, height);
  CHECK(after_hit < half);

  return suite_test::done("hull-hud");
}
