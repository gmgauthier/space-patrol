/* SPDX-License-Identifier: Unlicense */

#include "playfield.hpp"
#include "starfield.hpp"
#include "check.hpp"

#include <gdk/gdkkeysyms.h>
#include <gtkmm.h>

#include <algorithm>
#include <cmath>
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

  void press_s()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_s;
    on_key_press_event(&key);
  }
};

void finish_warp(space_patrol::Playfield& field)
{
  for (int i = 0; i < 80 && field.world().warping(); ++i)
    field.tick(0.05);
}

void finish_dock(space_patrol::Playfield& field)
{
  for (int i = 0; i < 80 && field.world().docking(); ++i)
    field.tick(0.05);
}

void pixel_rgb(const Cairo::RefPtr<Cairo::ImageSurface>& surface, int x, int y, int& r, int& g,
               int& b)
{
  surface->flush();
  const unsigned char* px = surface->get_data() + y * surface->get_stride() + x * 4;
  b = px[0];
  g = px[1];
  r = px[2];
}

int count_if(const Cairo::RefPtr<Cairo::ImageSurface>& surface, int x0, int y0, int x1, int y1,
             bool (*pred)(int, int, int))
{
  surface->flush();
  int count = 0;
  for (int y = y0; y < y1; ++y) {
    for (int x = x0; x < x1; ++x) {
      int r = 0;
      int g = 0;
      int b = 0;
      pixel_rgb(surface, x, y, r, g, b);
      if (pred(r, g, b))
        ++count;
    }
  }
  return count;
}

bool vale_shade(int r, int g, int b)
{
  return g > r + 8 && g > b && g > 50 && r < 90;
}

bool dune_shade(int r, int g, int b)
{
  return r > 80 && g > 40 && g < r && b < 90;
}

bool nival_shade(int r, int g, int b)
{
  return b > 140 && g > 120 && r > 70 && b >= g - 8;
}

bool station_hull(int r, int g, int b)
{
  return r > 60 && r < 140 && g > 70 && g < 150 && b > 50 && b < 120 && g >= r - 8;
}

bool station_light(int r, int g, int b)
{
  return r > 200 && g > 160 && b < 120;
}

bool bolt_hot(int r, int g, int b)
{
  return r > 200 && g > 70 && g < 200 && b < 120;
}

bool muzzle_hot(int r, int g, int b)
{
  return r > 220 && g > 140 && b < 180;
}

bool shield_flash(int r, int g, int b)
{
  return b > r + 20 && g > r + 10 && b > 70;
}

bool hull_flash(int r, int g, int b)
{
  return r > g + 30 && r > b + 30 && r > 80;
}

bool raider_wing(int r, int g, int b)
{
  return r > 140 && r < 220 && g < 90 && b < 80 && r > g + 50;
}

bool command_hull(int r, int g, int b)
{
  return b > 140 && r > 90 && r < 220 && g < 140 && b > g + 20;
}

bool command_lamp(int r, int g, int b)
{
  return r > 200 && g > 160 && b < 140;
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

  const int width = 840;
  const int height = 600;
  auto surface = Cairo::ImageSurface::create(Cairo::FORMAT_ARGB32, width, height);
  auto cr = Cairo::Context::create(surface);

  space_patrol::Playfield vale;
  vale.new_run();
  vale.paint_to(cr, width, height);
  const int vale_band = count_if(surface, 40, 450, 200, 500, vale_shade);
  CHECK(vale_band > 80);
  int vr = 0;
  int vg = 0;
  int vb = 0;
  pixel_rgb(surface, 80, 470, vr, vg, vb);
  int vr2 = 0;
  int vg2 = 0;
  int vb2 = 0;
  pixel_rgb(surface, 80, 530, vr2, vg2, vb2);
  CHECK(vr != vr2 || vg != vg2 || vb != vb2);

  bool saw_wing = false;
  for (const space_patrol::Raider& raider : vale.battle().raiders()) {
    if (!raider.alive || raider.z < space_patrol::Starfield::kNear)
      continue;
    space_patrol::Star mark;
    mark.x = raider.x;
    mark.y = raider.y;
    mark.z = raider.z;
    const space_patrol::ScreenStar shot = vale.battle().starfield().project(mark, width, height);
    const double size = std::clamp(26.0 / raider.z, 6.0, 20.0);
    const int wx = static_cast<int>(shot.x - size * 0.75);
    const int wy = static_cast<int>(shot.y - size * 0.50);
    if (wx < 2 || wy < 40 || wx >= width - 2 || wy >= height - 40)
      continue;
    int wr = 0;
    int wg = 0;
    int wb = 0;
    pixel_rgb(surface, wx, wy, wr, wg, wb);
    if (raider_wing(wr, wg, wb))
      saw_wing = true;
  }
  CHECK(saw_wing);

  ChartField chart;
  chart.new_run();
  chart.open_chart();
  const space_patrol::Vec2 dune = chart.world().body_pos(2);
  chart.world().set_cursor(dune.x, dune.y);
  CHECK(chart.world().request_warp());
  finish_warp(chart);
  CHECK(chart.world().place_name() == "DUNE");
  chart.paint_to(cr, width, height);
  CHECK(count_if(surface, 40, 450, 220, 520, dune_shade) > 80);

  chart.open_chart();
  const space_patrol::Vec2 nival = chart.world().body_pos(1);
  chart.world().set_cursor(nival.x, nival.y);
  CHECK(chart.world().request_warp());
  finish_warp(chart);
  CHECK(chart.world().place_name() == "NIVAL");
  chart.paint_to(cr, width, height);
  CHECK(count_if(surface, 40, 450, 220, 520, nival_shade) > 80);

  chart.open_chart();
  chart.paint_to(cr, width, height);
  int vx = 0;
  int vy = 0;
  chart_xy(width, height, chart.world().body_pos(space_patrol::World::kVale), vx, vy);
  int top_r = 0;
  int top_g = 0;
  int top_b = 0;
  pixel_rgb(surface, vx, vy - 3, top_r, top_g, top_b);
  int bot_r = 0;
  int bot_g = 0;
  int bot_b = 0;
  pixel_rgb(surface, vx, vy + 3, bot_r, bot_g, bot_b);
  CHECK(top_r != bot_r || top_g != bot_g || top_b != bot_b);

  ChartField harbour;
  harbour.new_run();
  harbour.open_chart();
  const space_patrol::Vec2 station =
      harbour.world().body_pos(space_patrol::World::kFirstStation);
  harbour.world().set_cursor(station.x, station.y);
  CHECK(harbour.world().request_warp());
  finish_warp(harbour);
  finish_dock(harbour);
  CHECK(harbour.world().location() == space_patrol::World::kFirstStation);
  CHECK(!harbour.battle().over_world());
  harbour.paint_to(cr, width, height);
  const int hull = count_if(surface, 250, 300, 590, 420, station_hull);
  const int lights = count_if(surface, 250, 300, 590, 420, station_light);
  CHECK(hull > 400);
  CHECK(lights > 20);

  space_patrol::Playfield fight;
  fight.new_run();
  bool saw_bolt = false;
  bool saw_burst = false;
  for (int i = 0; i < 120 && !(saw_bolt && saw_burst); ++i) {
    fight.tick(0.05);
    if (fight.flash_left() > 0.0)
      continue;
    for (const space_patrol::Bolt& bolt : fight.battle().bolts()) {
      space_patrol::Star mark;
      mark.x = bolt.x;
      mark.y = bolt.y;
      mark.z = bolt.z;
      const space_patrol::ScreenStar shot = fight.battle().starfield().project(mark, width, height);
      const int sx = static_cast<int>(shot.x);
      const int sy = static_cast<int>(shot.y);
      if (sx < 18 || sy < 52 || sx >= width - 18 || sy >= height - 50)
        continue;
      fight.paint_to(cr, width, height);
      const int hot = count_if(surface, sx - 10, sy - 10, sx + 11, sy + 11, bolt_hot);
      if (hot > 18)
        saw_bolt = true;
      if (bolt.age < 0.14) {
        const int muzzle = count_if(surface, sx - 18, sy - 18, sx + 19, sy + 19, muzzle_hot);
        if (muzzle > 24)
          saw_burst = true;
      }
    }
  }
  CHECK(saw_bolt);
  CHECK(saw_burst);

  ChartField flash;
  flash.new_run();
  CHECK(flash.flash_left() == 0.0);
  flash.paint_to(cr, width, height);
  int sky_r = 0;
  int sky_g = 0;
  int sky_b = 0;
  pixel_rgb(surface, 40, 80, sky_r, sky_g, sky_b);
  CHECK(!shield_flash(sky_r, sky_g, sky_b));
  CHECK(!hull_flash(sky_r, sky_g, sky_b));

  bool shield_hit = false;
  double energy_prev = flash.world().energy();
  for (int i = 0; i < 240 && !shield_hit; ++i) {
    flash.tick(0.03);
    if (energy_prev - flash.world().energy() >= 3.0)
      shield_hit = true;
    energy_prev = flash.world().energy();
  }
  CHECK(shield_hit);
  CHECK(flash.world().hull() == 100.0);
  CHECK(flash.flash_left() > 0.0);
  CHECK(!flash.flash_hull());
  flash.paint_to(cr, width, height);
  pixel_rgb(surface, 40, 80, sky_r, sky_g, sky_b);
  CHECK(shield_flash(sky_r, sky_g, sky_b));
  flash.toggle_pause();
  const double paused_flash = flash.flash_left();
  for (int i = 0; i < 8; ++i)
    flash.tick(0.03);
  CHECK(flash.flash_left() == paused_flash);
  flash.toggle_pause();
  for (int i = 0; i < 80 && flash.flash_left() > 0.0; ++i)
    flash.tick(0.03);
  CHECK(flash.flash_left() == 0.0);

  flash.press_s();
  CHECK(!flash.battle().shields());
  const double hull_before = flash.world().hull();
  for (int i = 0; i < 240 && flash.world().hull() >= hull_before; ++i)
    flash.tick(0.03);
  CHECK(flash.world().hull() < hull_before);
  CHECK(flash.flash_left() > 0.0);
  CHECK(flash.flash_hull());
  flash.paint_to(cr, width, height);
  pixel_rgb(surface, 40, 80, sky_r, sky_g, sky_b);
  CHECK(hull_flash(sky_r, sky_g, sky_b));

  ChartField closer;
  closer.new_run();
  closer.battle().begin_fight(0, 0, true);
  CHECK(closer.battle().command_alive());
  bool saw_beam = false;
  bool saw_lamp_on = false;
  bool saw_lamp_off = false;
  for (int i = 0; i < 80 && !(saw_beam && saw_lamp_on && saw_lamp_off); ++i) {
    closer.tick(0.05);
    if (!closer.battle().command_alive() || closer.flash_left() > 0.0)
      continue;
    space_patrol::Star mark;
    mark.x = closer.battle().command().x;
    mark.y = closer.battle().command().y;
    mark.z = closer.battle().command().z;
    const space_patrol::ScreenStar shot = closer.battle().starfield().project(mark, width, height);
    const double size = std::clamp(42.0 / closer.battle().command().z, 10.0, 28.0);
    const int cx = static_cast<int>(shot.x);
    const int cy = static_cast<int>(shot.y);
    if (cx < 24 || cy < 56 || cx >= width - 24 || cy >= height - 56)
      continue;
    closer.paint_to(cr, width, height);
    const int beam_x = static_cast<int>(shot.x - size * 1.20 + size * 0.23);
    const int beam_y = static_cast<int>(shot.y - size * 0.36);
    if (beam_x >= 0 && beam_y >= 0 && beam_x < width && beam_y < height) {
      int br = 0;
      int bg = 0;
      int bb = 0;
      pixel_rgb(surface, beam_x, beam_y, br, bg, bb);
      if (command_hull(br, bg, bb))
        saw_beam = true;
    }
    const int lamp_x = cx;
    const int lamp_y = static_cast<int>(shot.y - size * 0.86 * 0.50 - size * 0.22);
    if (lamp_x >= 0 && lamp_y >= 0 && lamp_x < width && lamp_y < height) {
      int lr = 0;
      int lg = 0;
      int lb = 0;
      pixel_rgb(surface, lamp_x, lamp_y, lr, lg, lb);
      if (command_lamp(lr, lg, lb))
        saw_lamp_on = true;
      else if (saw_lamp_on)
        saw_lamp_off = true;
    }
  }
  CHECK(saw_beam);
  CHECK(saw_lamp_on);
  CHECK(saw_lamp_off);
  closer.toggle_pause();
  const double paused_age = closer.battle().command().age;
  for (int i = 0; i < 8; ++i)
    closer.tick(0.05);
  CHECK(closer.battle().command().age == paused_age);

  return suite_test::done("m7-anim");
}
