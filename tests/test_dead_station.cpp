/* SPDX-License-Identifier: Unlicense */

#include "playfield.hpp"
#include "check.hpp"

#include <gdk/gdkkeysyms.h>
#include <gtkmm.h>

#include <algorithm>
#include <string>

namespace {

class ChartField : public space_patrol::Playfield {
 public:
  void open_chart()
  {
    GdkEventKey space{};
    space.type = GDK_KEY_PRESS;
    space.keyval = GDK_KEY_space;
    on_key_press_event(&space);
  }
};

int count_live_station(const Cairo::RefPtr<Cairo::ImageSurface>& surface, int x, int y)
{
  surface->flush();
  const unsigned char* data = surface->get_data();
  const int stride = surface->get_stride();
  int count = 0;
  for (int py = y - 5; py <= y + 5; ++py) {
    for (int px = x - 5; px <= x + 5; ++px) {
      const unsigned char* pixel = data + py * stride + px * 4;
      const int b = pixel[0];
      const int g = pixel[1];
      const int r = pixel[2];
      if (r > 140 && g > 160 && b > 90 && b < 170)
        ++count;
    }
  }
  return count;
}

void chart_xy(int width, int height, space_patrol::Vec2 p, int& x, int& y)
{
  const double cx = width * 0.5;
  const double cy = height * 0.50;
  const double span = std::min(width, height) * 0.40;
  const double scale = span / space_patrol::World::kRim;
  x = static_cast<int>(cx + p.x * scale);
  y = static_cast<int>(cy - p.y * scale);
}

}  // namespace

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);

  ChartField field;
  field.new_run();
  field.open_chart();
  CHECK(field.battle().view() == space_patrol::View::Chart);

  const int station = space_patrol::World::kFirstStation;
  const space_patrol::Vec2 harbour = field.world().body_pos(station);
  field.world().set_cursor(harbour.x, harbour.y);
  CHECK(field.world().circled() == station);
  CHECK(field.world().chart_readout().find("HARBOUR") != std::string::npos);

  const int width = 840;
  const int height = 600;
  int sx = 0;
  int sy = 0;
  chart_xy(width, height, harbour, sx, sy);
  auto surface = Cairo::ImageSurface::create(Cairo::FORMAT_ARGB32, width, height);
  auto cr = Cairo::Context::create(surface);
  field.paint_to(cr, width, height);
  const int live = count_live_station(surface, sx, sy);
  CHECK(live > 20);

  const int group = field.world().add_group(station, 1, 0, false, harbour);
  field.world().set_group_attacking(group, true);
  field.world().tick(space_patrol::World::kStationPeriod);
  CHECK(!field.world().body(station).alive);
  CHECK(field.world().stations_left() == 2);

  const space_patrol::Vec2 dead = field.world().body_pos(station);
  field.world().set_cursor(dead.x, dead.y);
  CHECK(field.world().circled() == station);
  CHECK(field.world().chart_readout().find("GONE") != std::string::npos);
  CHECK(!field.world().request_warp());
  CHECK(!field.world().warping());

  field.paint_to(cr, width, height);
  const int gone = count_live_station(surface, sx, sy);
  CHECK(gone < live);
  CHECK(gone < 8);

  return suite_test::done("dead-station");
}
