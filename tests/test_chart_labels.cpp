/* SPDX-License-Identifier: Unlicense */

#include "playfield.hpp"
#include "check.hpp"

#include <gdk/gdkkeysyms.h>
#include <gtkmm.h>

#include <algorithm>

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

void chart_xy(int width, int height, space_patrol::Vec2 p, double& x, double& y)
{
  const double cx = width * 0.5;
  const double cy = height * 0.50;
  const double span = std::min(width, height) * 0.40;
  const double scale = span / space_patrol::World::kRim;
  x = cx + p.x * scale;
  y = cy - p.y * scale;
}

bool label_pixel(const unsigned char* pixel)
{
  const int b = pixel[0];
  const int g = pixel[1];
  const int r = pixel[2];
  return r > 150 && g > 160 && b > 180;
}

int count_label(const Cairo::RefPtr<Cairo::ImageSurface>& surface, int x0, int y0, int x1,
                int y1)
{
  surface->flush();
  const unsigned char* data = surface->get_data();
  const int stride = surface->get_stride();
  const int width = surface->get_width();
  const int height = surface->get_height();
  x0 = std::max(0, x0);
  y0 = std::max(0, y0);
  x1 = std::min(width - 1, x1);
  y1 = std::min(height - 1, y1);
  int count = 0;
  for (int y = y0; y <= y1; ++y) {
    for (int x = x0; x <= x1; ++x) {
      if (label_pixel(data + y * stride + x * 4))
        ++count;
    }
  }
  return count;
}

int gap_labels(const Cairo::RefPtr<Cairo::ImageSurface>& surface, double vx, double vy,
               double px, double py)
{
  const int x0 = static_cast<int>(std::min(vx, px) - 28);
  const int x1 = static_cast<int>(std::max(vx, px) + 28);
  int y0 = 0;
  int y1 = 0;
  if (py < vy) {
    y0 = static_cast<int>(py + 5);
    y1 = static_cast<int>(vy - 7);
  } else {
    y0 = static_cast<int>(vy + 7);
    y1 = static_cast<int>(py - 5);
  }
  if (y1 <= y0)
    return 0;
  return count_label(surface, x0, y0, x1, y1);
}

int near_labels(const Cairo::RefPtr<Cairo::ImageSurface>& surface, double x, double y)
{
  const int above = count_label(surface, static_cast<int>(x - 28), static_cast<int>(y - 30),
                                static_cast<int>(x + 28), static_cast<int>(y - 14));
  const int below = count_label(surface, static_cast<int>(x - 28), static_cast<int>(y + 14),
                                static_cast<int>(x + 28), static_cast<int>(y + 30));
  const int left = count_label(surface, static_cast<int>(x - 60), static_cast<int>(y - 8),
                               static_cast<int>(x - 14), static_cast<int>(y + 10));
  const int right = count_label(surface, static_cast<int>(x + 14), static_cast<int>(y - 8),
                                static_cast<int>(x + 60), static_cast<int>(y + 10));
  return above + below + left + right;
}

}  // namespace

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);

  ChartField field;
  field.new_run();
  field.open_chart();
  CHECK(field.battle().view() == space_patrol::View::Chart);

  const int width = 840;
  const int height = 600;
  auto surface = Cairo::ImageSurface::create(Cairo::FORMAT_ARGB32, width, height);
  auto cr = Cairo::Context::create(surface);

  const int moon = 4;
  double vx = 0;
  double vy = 0;
  double px = 0;
  double py = 0;
  chart_xy(width, height, field.world().body_pos(space_patrol::World::kVale), vx, vy);
  chart_xy(width, height, field.world().body_pos(moon), px, py);
  CHECK(py < vy);

  field.paint_to(cr, width, height);
  CHECK(near_labels(surface, px, py) > 20);
  CHECK(near_labels(surface, vx, vy) > 20);
  CHECK(gap_labels(surface, vx, vy, px, py) < 12);

  for (int step = 0; step < 80; ++step) {
    field.world().tick(0.10);
    chart_xy(width, height, field.world().body_pos(space_patrol::World::kVale), vx, vy);
    chart_xy(width, height, field.world().body_pos(moon), px, py);
    if (py > vy + 16.0)
      break;
  }
  CHECK(py > vy + 16.0);

  field.paint_to(cr, width, height);
  CHECK(near_labels(surface, px, py) > 20);
  CHECK(near_labels(surface, vx, vy) > 20);
  CHECK(gap_labels(surface, vx, vy, px, py) < 12);

  return suite_test::done("chart-labels");
}
