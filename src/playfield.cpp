/* SPDX-License-Identifier: Unlicense */

#include "playfield.hpp"

#include <gdk/gdkkeysyms.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace space_patrol {
namespace {

void set_rgb(const Cairo::RefPtr<Cairo::Context>& cr, double r, double g, double b)
{
  cr->set_source_rgb(r, g, b);
}

struct ChartMap {
  double cx = 0;
  double cy = 0;
  double scale = 1;
};

ChartMap chart_map(int width, int height)
{
  ChartMap map;
  map.cx = width * 0.5;
  map.cy = height * 0.50;
  const double span = std::min(width, height) * 0.40;
  map.scale = span / World::kRim;
  return map;
}

void chart_xy(const ChartMap& map, Vec2 p, double& x, double& y)
{
  x = map.cx + p.x * map.scale;
  y = map.cy - p.y * map.scale;
}

void body_colour(BodyKind kind, const char* name, double& r, double& g, double& b)
{
  if (kind == BodyKind::Station) {
    r = 0.72;
    g = 0.78;
    b = 0.55;
    return;
  }
  const std::string n = name;
  if (n == "NIVAL") {
    r = 0.72;
    g = 0.84;
    b = 0.95;
  } else if (n == "DUNE") {
    r = 0.82;
    g = 0.62;
    b = 0.32;
  } else if (n == "PELLA") {
    r = 0.62;
    g = 0.66;
    b = 0.68;
  } else if (kind == BodyKind::Moon) {
    r = 0.70;
    g = 0.74;
    b = 0.68;
  } else {
    r = 0.28;
    g = 0.62;
    b = 0.40;
  }
}

struct WorldLook {
  double fill_r = 0.10;
  double fill_g = 0.28;
  double fill_b = 0.22;
  double line_r = 0.18;
  double line_g = 0.46;
  double line_b = 0.34;
  double band_r[4] = {0.08, 0.12, 0.16, 0.22};
  double band_g[4] = {0.22, 0.30, 0.38, 0.46};
  double band_b[4] = {0.16, 0.22, 0.26, 0.30};
  double patch_r = 0.34;
  double patch_g = 0.52;
  double patch_b = 0.28;
};

WorldLook look_for(const std::string& place)
{
  WorldLook look;
  if (place == "NIVAL") {
    look.fill_r = 0.42;
    look.fill_g = 0.58;
    look.fill_b = 0.72;
    look.line_r = 0.78;
    look.line_g = 0.90;
    look.line_b = 0.98;
    look.band_r[0] = 0.34;
    look.band_g[0] = 0.50;
    look.band_b[0] = 0.66;
    look.band_r[1] = 0.46;
    look.band_g[1] = 0.62;
    look.band_b[1] = 0.76;
    look.band_r[2] = 0.58;
    look.band_g[2] = 0.74;
    look.band_b[2] = 0.86;
    look.band_r[3] = 0.78;
    look.band_g[3] = 0.90;
    look.band_b[3] = 0.96;
    look.patch_r = 0.88;
    look.patch_g = 0.94;
    look.patch_b = 0.98;
  } else if (place == "DUNE") {
    look.fill_r = 0.48;
    look.fill_g = 0.32;
    look.fill_b = 0.14;
    look.line_r = 0.82;
    look.line_g = 0.62;
    look.line_b = 0.28;
    look.band_r[0] = 0.38;
    look.band_g[0] = 0.24;
    look.band_b[0] = 0.10;
    look.band_r[1] = 0.52;
    look.band_g[1] = 0.34;
    look.band_b[1] = 0.14;
    look.band_r[2] = 0.66;
    look.band_g[2] = 0.46;
    look.band_b[2] = 0.18;
    look.band_r[3] = 0.78;
    look.band_g[3] = 0.58;
    look.band_b[3] = 0.24;
    look.patch_r = 0.30;
    look.patch_g = 0.18;
    look.patch_b = 0.08;
  } else if (place == "PELLA") {
    look.fill_r = 0.28;
    look.fill_g = 0.30;
    look.fill_b = 0.32;
    look.line_r = 0.62;
    look.line_g = 0.66;
    look.line_b = 0.68;
    look.band_r[0] = 0.22;
    look.band_g[0] = 0.24;
    look.band_b[0] = 0.26;
    look.band_r[1] = 0.32;
    look.band_g[1] = 0.34;
    look.band_b[1] = 0.36;
    look.band_r[2] = 0.42;
    look.band_g[2] = 0.44;
    look.band_b[2] = 0.46;
    look.band_r[3] = 0.54;
    look.band_g[3] = 0.56;
    look.band_b[3] = 0.58;
    look.patch_r = 0.18;
    look.patch_g = 0.18;
    look.patch_b = 0.20;
  }
  return look;
}

void paint_world_horizon(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height,
                         const std::string& place)
{
  const double horizon = height * 0.72;
  const WorldLook look = look_for(place);
  cr->save();
  cr->move_to(0, height);
  cr->line_to(0, horizon);
  cr->curve_to(width * 0.35, horizon - 18, width * 0.65, horizon - 18, width, horizon);
  cr->line_to(width, height);
  cr->close_path();
  cr->clip();
  cr->set_source_rgb(look.fill_r, look.fill_g, look.fill_b);
  cr->paint();
  const double top = horizon - 18.0;
  const double band_h = (height - top) / 4.0;
  for (int i = 0; i < 4; ++i) {
    cr->set_source_rgb(look.band_r[i], look.band_g[i], look.band_b[i]);
    cr->rectangle(0, top + i * band_h, width, band_h + 1.0);
    cr->fill();
  }
  cr->set_source_rgb(look.patch_r, look.patch_g, look.patch_b);
  cr->rectangle(width * 0.10, horizon + 10.0, 54.0, 16.0);
  cr->fill();
  cr->rectangle(width * 0.38, horizon + 28.0, 72.0, 18.0);
  cr->fill();
  cr->rectangle(width * 0.68, horizon + 14.0, 48.0, 14.0);
  cr->fill();
  cr->rectangle(width * 0.22, horizon + 52.0, 36.0, 12.0);
  cr->fill();
  cr->restore();
  cr->set_source_rgb(look.line_r, look.line_g, look.line_b);
  cr->set_line_width(2.0);
  cr->move_to(0, horizon);
  cr->curve_to(width * 0.35, horizon - 18, width * 0.65, horizon - 18, width, horizon);
  cr->stroke();
}

void paint_chart_world(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, double radius,
                       const Body& body)
{
  double r = 0;
  double g = 0;
  double b = 0;
  body_colour(body.kind, body.name, r, g, b);
  cr->save();
  cr->arc(x, y, radius, 0, 2.0 * M_PI);
  cr->clip();
  cr->set_source_rgb(r, g, b);
  cr->paint();
  cr->set_source_rgb(std::min(1.0, r + 0.16), std::min(1.0, g + 0.16), std::min(1.0, b + 0.12));
  cr->rectangle(x - radius, y - radius, radius * 2.0, radius * 0.70);
  cr->fill();
  cr->set_source_rgb(std::max(0.0, r - 0.14), std::max(0.0, g - 0.12), std::max(0.0, b - 0.10));
  cr->rectangle(x - radius, y + radius * 0.20, radius * 2.0, radius);
  cr->fill();
  cr->restore();
}

void paint_raider_ship(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, double size)
{
  cr->set_source_rgb(0.92, 0.42, 0.28);
  cr->move_to(x, y - size);
  cr->line_to(x + size * 0.72, y);
  cr->line_to(x, y + size * 0.55);
  cr->line_to(x - size * 0.72, y);
  cr->close_path();
  cr->fill();
  cr->set_source_rgb(0.98, 0.78, 0.42);
  cr->set_line_width(1.2);
  cr->move_to(x, y - size);
  cr->line_to(x + size * 0.72, y);
  cr->line_to(x, y + size * 0.55);
  cr->line_to(x - size * 0.72, y);
  cr->close_path();
  cr->stroke();

  auto wing = [&](double side) {
    const double outer = x + side * size * 0.92;
    const double inner = x + side * size * 0.58;
    const double top = y - size * 0.82;
    const double bot = y + size * 0.62;
    const double x0 = std::min(outer, inner);
    const double width = std::fabs(outer - inner);
    cr->set_source_rgb(0.72, 0.24, 0.14);
    cr->rectangle(x0, top, width, bot - top);
    cr->fill();
    cr->set_source_rgb(0.98, 0.78, 0.42);
    cr->set_line_width(1.0);
    cr->rectangle(x0, top, width, bot - top);
    cr->stroke();
  };
  wing(-1.0);
  wing(1.0);
}

void paint_saucer_ship(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, double size,
                       bool shields_up)
{
  const double half_w = size * 1.20;
  const double half_h = size * 0.36;
  const double dome = size * 0.40;
  const double hull_r = shields_up ? 0.38 : 0.78;
  const double hull_g = 0.72;
  const double hull_b = shields_up ? 0.90 : 0.30;

  cr->set_source_rgb(hull_r, hull_g, hull_b);
  cr->move_to(x - half_w, y);
  cr->line_to(x - half_w * 0.58, y - half_h * 0.78);
  cr->line_to(x - half_w * 0.18, y - half_h);
  cr->line_to(x + half_w * 0.18, y - half_h);
  cr->line_to(x + half_w * 0.58, y - half_h * 0.78);
  cr->line_to(x + half_w, y);
  cr->line_to(x + half_w * 0.58, y + half_h * 0.70);
  cr->line_to(x + half_w * 0.18, y + half_h * 0.86);
  cr->line_to(x - half_w * 0.18, y + half_h * 0.86);
  cr->line_to(x - half_w * 0.58, y + half_h * 0.70);
  cr->close_path();
  cr->fill();

  cr->set_source_rgb(hull_r * 0.58, hull_g * 0.58, hull_b * 0.58);
  cr->move_to(x - half_w * 0.72, y + half_h * 0.18);
  cr->line_to(x - half_w * 0.18, y + half_h * 0.86);
  cr->line_to(x + half_w * 0.18, y + half_h * 0.86);
  cr->line_to(x + half_w * 0.72, y + half_h * 0.18);
  cr->close_path();
  cr->fill();

  cr->set_source_rgb(shields_up ? 0.62 : 0.92, shields_up ? 0.88 : 0.82, shields_up ? 0.98 : 0.42);
  cr->save();
  cr->translate(x, y - half_h * 0.42);
  cr->scale(dome, dome * 0.70);
  cr->arc(0.0, 0.0, 1.0, M_PI, 2.0 * M_PI);
  cr->restore();
  cr->fill();
}

void paint_command_ship(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, double size,
                        double age)
{
  const double half_w = size * 1.20;
  const double spar_h = size * 0.28;
  const double beam_h = size * 0.86;
  const double flange_w = size * 0.46;
  const double flange_h = size * 0.20;
  const double web_w = size * 0.18;
  const bool lamp_on = std::fmod(age, 0.70) < 0.35;

  auto ibeam = [&](double cx) {
    cr->rectangle(cx - flange_w * 0.50, y - beam_h * 0.50, flange_w, flange_h);
    cr->fill();
    cr->rectangle(cx - web_w * 0.50, y - beam_h * 0.50, web_w, beam_h);
    cr->fill();
    cr->rectangle(cx - flange_w * 0.50, y + beam_h * 0.50 - flange_h, flange_w, flange_h);
    cr->fill();
  };

  cr->set_source_rgb(0.72, 0.38, 0.82);
  cr->rectangle(x - half_w, y - spar_h * 0.50, half_w * 2.0, spar_h);
  cr->fill();
  ibeam(x - half_w + flange_w * 0.50);
  ibeam(x + half_w - flange_w * 0.50);

  cr->set_source_rgb(0.42, 0.20, 0.50);
  cr->rectangle(x - half_w * 0.62, y + spar_h * 0.08, half_w * 1.24, spar_h * 0.34);
  cr->fill();

  cr->set_source_rgb(0.86, 0.62, 0.94);
  cr->set_line_width(1.1);
  cr->move_to(x, y - spar_h * 0.50);
  cr->line_to(x, y - beam_h * 0.50 - size * 0.18);
  cr->stroke();

  cr->set_source_rgb(lamp_on ? 1.0 : 0.42, lamp_on ? 0.92 : 0.28, lamp_on ? 0.42 : 0.16);
  cr->arc(x, y - beam_h * 0.50 - size * 0.22, std::max(1.6, size * 0.14), 0, 2.0 * M_PI);
  cr->fill();
}

void paint_station_harbour(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  const double cx = width * 0.50;
  const double cy = height * 0.58;
  const double hull_w = std::min(width * 0.46, 340.0);
  const double hull_h = 62.0;

  cr->set_source_rgb(0.30, 0.34, 0.28);
  cr->rectangle(cx - hull_w * 0.50, cy - hull_h * 0.28, hull_w, hull_h);
  cr->fill();
  cr->set_source_rgb(0.46, 0.50, 0.38);
  cr->rectangle(cx - hull_w * 0.42, cy - hull_h * 0.62, hull_w * 0.84, 22.0);
  cr->fill();
  cr->set_source_rgb(0.22, 0.24, 0.20);
  cr->rectangle(cx - 28.0, cy + hull_h * 0.42, 56.0, 36.0);
  cr->fill();

  cr->save();
  cr->translate(cx, cy);
  cr->scale(1.0, 0.36);
  cr->set_source_rgb(0.78, 0.82, 0.55);
  cr->set_line_width(8.0);
  cr->arc(0, 0, hull_w * 0.46, 0, 2.0 * M_PI);
  cr->stroke();
  cr->set_source_rgb(0.92, 0.94, 0.70);
  cr->set_line_width(2.4);
  cr->arc(0, 0, hull_w * 0.46, 0, 2.0 * M_PI);
  cr->stroke();
  cr->restore();

  cr->set_source_rgb(0.98, 0.86, 0.32);
  for (int i = 0; i < 7; ++i) {
    const double lx = cx - hull_w * 0.36 + i * (hull_w * 0.12);
    cr->arc(lx, cy + 8.0, 3.4, 0, 2.0 * M_PI);
    cr->fill();
  }
  cr->set_source_rgb(0.42, 0.92, 0.88);
  cr->arc(cx - hull_w * 0.28, cy - 16.0, 4.0, 0, 2.0 * M_PI);
  cr->fill();
  cr->arc(cx + hull_w * 0.28, cy - 16.0, 4.0, 0, 2.0 * M_PI);
  cr->fill();
}

int moon_of(const World& world, int parent)
{
  for (int i = 0; i < static_cast<int>(world.bodies().size()); ++i) {
    if (world.body(i).parent == parent)
      return i;
  }
  return -1;
}

struct LabelBox {
  double x0 = 0;
  double y0 = 0;
  double x1 = 0;
  double y1 = 0;
};

struct LabelSpot {
  double lx = 0;
  double ly = 0;
  LabelBox box;
};

bool boxes_overlap(LabelBox a, LabelBox b)
{
  return a.x0 < b.x1 && a.x1 > b.x0 && a.y0 < b.y1 && a.y1 > b.y0;
}

bool hits_any(LabelBox box, const std::vector<LabelBox>& taken)
{
  for (const LabelBox& other : taken) {
    if (boxes_overlap(box, other))
      return true;
  }
  return false;
}

LabelBox text_box(double lx, double ly, const Cairo::TextExtents& extents)
{
  LabelBox box;
  box.x0 = lx + extents.x_bearing;
  box.y0 = ly + extents.y_bearing;
  box.x1 = box.x0 + extents.width;
  box.y1 = box.y0 + extents.height;
  return box;
}

LabelBox body_box(double x, double y, double radius)
{
  return {x - radius, y - radius, x + radius, y + radius};
}

LabelSpot spot_at(double x, double y, const Cairo::TextExtents& extents, int side)
{
  LabelSpot spot;
  if (side == 0) {
    spot.lx = x - extents.width * 0.5 - extents.x_bearing;
    spot.ly = y - 16.0;
  } else if (side == 1) {
    spot.lx = x - extents.width * 0.5 - extents.x_bearing;
    spot.ly = y + 24.0;
  } else if (side == 2) {
    spot.lx = x - 16.0 - extents.width - extents.x_bearing;
    spot.ly = y + 4.0;
  } else {
    spot.lx = x + 16.0;
    spot.ly = y + 4.0;
  }
  spot.box = text_box(spot.lx, spot.ly, extents);
  return spot;
}

int preferred_side(double away_x, double away_y)
{
  if (std::fabs(away_y) >= std::fabs(away_x))
    return away_y < 0.0 ? 0 : 1;
  return away_x < 0.0 ? 2 : 3;
}

LabelSpot choose_spot(double x, double y, const Cairo::TextExtents& extents, double away_x,
                      double away_y, const std::vector<LabelBox>& taken)
{
  const int first = preferred_side(away_x, away_y);
  int order[4] = {first, 0, 0, 0};
  if (first <= 1) {
    order[1] = 2;
    order[2] = 3;
    order[3] = first == 0 ? 1 : 0;
  } else {
    order[1] = 0;
    order[2] = 1;
    order[3] = first == 2 ? 3 : 2;
  }
  LabelSpot fallback = spot_at(x, y, extents, order[0]);
  for (int side : order) {
    const LabelSpot spot = spot_at(x, y, extents, side);
    if (!hits_any(spot.box, taken))
      return spot;
  }
  return fallback;
}

void draw_spot(const Cairo::RefPtr<Cairo::Context>& cr, const LabelSpot& spot, const char* name)
{
  cr->move_to(spot.lx, spot.ly);
  cr->show_text(name);
}

}  // namespace

Playfield::Playfield()
{
  set_can_focus(true);
  add_events(Gdk::KEY_PRESS_MASK | Gdk::KEY_RELEASE_MASK | Gdk::BUTTON_PRESS_MASK);
  set_size_request(640, 420);
  reset();
  hold_for_start();
}

void Playfield::reset()
{
  left_ = right_ = up_ = down_ = false;
  ctrl_held_ = false;
  joy_fire_was_ = joystick_.fire();
  world_.reset();
  battle_.reset(1);
  fight_group_id_ = -1;
  lose_shown_ = false;
  game_over_played_ = false;
  warp_sound_played_ = false;
  hull_hit_cues_ = 0;
  flash_left_ = 0;
  flash_hull_ = false;
  battle_.set_place_name(world_.place_name());
  battle_.set_over_world(world_.over_world());
  awaiting_start_ = false;
  start_fight();
  apply_held_keys();
  notify();
}

void Playfield::hold_for_start()
{
  awaiting_start_ = true;
  battle_.set_paused(true);
  world_.set_paused(true);
  notify();
}

void Playfield::tick(double dt)
{
  joystick_.poll();
  apply_held_keys();
  const bool joy_fire = joystick_.fire();
  if (joy_fire && !joy_fire_was_ && world_.lost() == Lose::None)
    fire();
  if (!joy_fire && joy_fire_was_ && !ctrl_held_)
    battle_.set_fire_held(false);
  else if (joy_fire)
    battle_.set_fire_held(true);
  joy_fire_was_ = joy_fire;

  if (world_.lost() != Lose::None) {
    if (!lose_shown_) {
      battle_.clear_fight();
      fight_group_id_ = -1;
      lose_shown_ = true;
    }
    decay_flash(dt);
    drive_sound();
    queue_draw();
    return;
  }
  world_.set_shields(battle_.shields());
  world_.tick(dt);
  if (world_.consume_arrival())
    arrive();
  else if (!world_.warping())
    meet_here();
  battle_.set_engines_ok(world_.engines_ok());
  battle_.set_weapons_ok(world_.weapons_ok());
  battle_.set_scanner_ok(world_.scanner_ok());
  battle_.tick(dt);
  decay_flash(dt);
  sync_campaign();
  drive_sound();
  queue_draw();
}

void Playfield::toggle_pause()
{
  if (awaiting_start_)
    return;
  battle_.toggle_pause();
  world_.set_paused(battle_.paused());
  notify();
}

void Playfield::new_run()
{
  reset();
  grab_focus();
}

void Playfield::set_joystick_device(const std::string& path)
{
  joystick_.set_path(path);
  joy_fire_was_ = false;
}

bool Playfield::enable_sound()
{
  sound_enabled_ = true;
  const bool ok = sound_.open();
  sound_.set_muted(muted_);
  return ok;
}

void Playfield::set_muted(bool muted)
{
  muted_ = muted;
  sound_.set_muted(muted_);
}

void Playfield::toggle_mute()
{
  set_muted(!muted_);
  notify();
}

void Playfield::drive_sound()
{
  const int pulses = battle_.take_pulse_cues();
  const int ions = battle_.take_ion_cues();
  const int misfires = battle_.take_misfire_cues();
  const int destroyed = battle_.take_destroy_cues();
  const int hull_hits = hull_hit_cues_;
  hull_hit_cues_ = 0;
  const bool warping = world_.warping();
  const bool warp_started = warping && !warp_sound_played_;
  if (warping)
    warp_sound_played_ = true;
  else
    warp_sound_played_ = false;
  if (!sound_enabled_)
    return;

  const bool lost = world_.lost() != Lose::None;
  const bool paused = battle_.paused();
  const bool chart = battle_.view() == View::Chart && !warping;
  sound_.set_engine(!lost && !paused, battle_.speed(), chart);
  sound_.set_alarm(alarm_wanted(world_.energy(), world_.hull(), lost, paused, muted_));
  for (int i = 0; i < pulses; ++i)
    sound_.play(Cue::Pulse);
  for (int i = 0; i < ions; ++i)
    sound_.play(Cue::Ion);
  for (int i = 0; i < misfires; ++i)
    sound_.play(Cue::Misfire);
  for (int i = 0; i < destroyed; ++i)
    sound_.play(Cue::Destroyed);
  for (int i = 0; i < hull_hits; ++i)
    sound_.play(Cue::Hit);
  if (warp_started)
    sound_.play(Cue::Warp);
  if (lost && !game_over_played_) {
    sound_.play(Cue::GameOver);
    game_over_played_ = true;
  }
}

void Playfield::feed_joystick_axis(int number, int value)
{
  joystick_.apply_axis(number, value);
}

void Playfield::feed_joystick_button(int number, bool down)
{
  joystick_.apply_button(number, down);
}

void Playfield::apply_held_keys()
{
  const int yaw = std::clamp((right_ ? 1 : 0) - (left_ ? 1 : 0) + joystick_.yaw(), -1, 1);
  const int vert = std::clamp((up_ ? 1 : 0) - (down_ ? 1 : 0) + joystick_.vert(), -1, 1);
  if (battle_.view() == View::Chart && !world_.warping()) {
    world_.set_stick(yaw, vert);
    battle_.set_yaw_input(0);
    battle_.set_speed_input(0);
    battle_.set_climb_input(0);
    return;
  }
  world_.set_stick(0, 0);
  battle_.set_yaw_input(yaw);
  if (battle_.over_world()) {
    battle_.set_speed_input(vert);
    battle_.set_climb_input(0);
  } else {
    battle_.set_speed_input(0);
    battle_.set_climb_input(vert);
  }
}

void Playfield::start_fight()
{
  const Group* group = world_.group_here();
  if (group != nullptr) {
    fight_group_id_ = group->id;
    battle_.begin_fight(group->raiders, group->saucers, group->command, group->command_hull);
  } else {
    fight_group_id_ = -1;
    battle_.clear_fight();
  }
}

void Playfield::meet_here()
{
  if (world_.group_here() == nullptr)
    return;
  if (battle_.engaged() && !battle_.fight_cleared())
    return;
  start_fight();
}

void Playfield::decay_flash(double dt)
{
  if (battle_.paused() || flash_left_ <= 0.0)
    return;
  flash_left_ = std::max(0.0, flash_left_ - dt);
}

void Playfield::sync_campaign()
{
  const int hits = battle_.take_cutter_hits();
  for (int i = 0; i < hits; ++i) {
    const double hull_before = world_.hull();
    const double energy_before = world_.energy();
    world_.note_hit();
    if (world_.hull() < hull_before) {
      ++hull_hit_cues_;
      flash_left_ = kFlashTime;
      flash_hull_ = true;
    } else if (world_.energy() < energy_before) {
      flash_left_ = kFlashTime;
      flash_hull_ = false;
    }
  }
  world_.add_score(battle_.take_raider_kills() * 100);
  world_.add_score(battle_.take_saucer_kills() * 500);
  world_.add_score(battle_.take_command_kills() * 5000);
  if (fight_group_id_ >= 0) {
    const Group* fought = world_.group_by_id(fight_group_id_);
    if (fought != nullptr) {
      bool command = battle_.command_alive();
      int hull = battle_.command_hull();
      if (!command && fought->command && !battle_.fight_cleared()) {
        command = true;
        hull = fought->command_hull;
      }
      world_.note_group(fight_group_id_, battle_.raiders_alive(), battle_.saucers_left(), command,
                        hull);
      if (world_.group_by_id(fight_group_id_) == nullptr)
        fight_group_id_ = -1;
    } else {
      fight_group_id_ = -1;
    }
  }
  if (world_.lost() != Lose::None && world_.score() > high_score_) {
    high_score_ = world_.score();
    high_score_changed_ = true;
  }
}

void Playfield::set_high_score(int high_score)
{
  high_score_ = std::max(0, high_score);
}

bool Playfield::consume_high_score_changed()
{
  if (!high_score_changed_)
    return false;
  high_score_changed_ = false;
  return true;
}

void Playfield::fire()
{
  if (world_.warping() || battle_.paused() || world_.lost() != Lose::None)
    return;
  if (battle_.view() == View::Chart) {
    if (!world_.request_warp()) {
      notify();
      return;
    }
    battle_.set_view(View::Cockpit);
    apply_held_keys();
    notify();
    return;
  }
  battle_.set_fire_held(true);
  battle_.note_fire();
  notify();
}

void Playfield::arrive()
{
  battle_.set_place_name(world_.place_name());
  battle_.set_over_world(world_.over_world());
  battle_.set_view(View::Cockpit);
  start_fight();
  apply_held_keys();
}

void Playfield::notify()
{
  queue_draw();
  changed_.emit();
}

std::string Playfield::hud_message() const
{
  if (world_.lost() != Lose::None)
    return world_.lose_message() + "  " + world_.rank();
  if (awaiting_start_)
    return "PRESS F2 TO PLAY";
  if (battle_.paused())
    return "GAME PAUSED";
  if (world_.warping())
    return "WARP";
  if (world_.docking())
    return "DOCKING";
  if (battle_.view() == View::Chart) {
    if (world_.energy() > 0.0 && world_.energy() <= World::kEnergyLow)
      return "ENERGY LOW";
    return world_.chart_message();
  }
  const std::string fight = battle_.message();
  if (world_.energy() > 0.0 && world_.energy() <= World::kEnergyLow &&
      (fight.rfind("ORBIT ", 0) == 0 || fight == "OPEN SPACE"))
    return "ENERGY LOW";
  return fight;
}

void Playfield::paint_to(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  if (battle_.view() == View::Chart && !world_.warping())
    paint_chart(cr, width, height);
  else
    paint_cockpit(cr, width, height);
  paint_hud(cr, width, height);
  paint_start(cr, width, height);
  paint_flash(cr, width, height);
}

bool Playfield::on_draw(const Cairo::RefPtr<Cairo::Context>& cr)
{
  paint_to(cr, get_allocated_width(), get_allocated_height());
  return true;
}

void Playfield::paint_cockpit(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  set_rgb(cr, 0.02, 0.04, 0.09);
  cr->paint();

  for (const Star& star : battle_.starfield().stars()) {
    const ScreenStar shot = battle_.starfield().project(star, width, height);
    if (shot.x < 0 || shot.y < 0 || shot.x >= width || shot.y >= height)
      continue;
    const double glow = std::clamp(1.15 - star.z / Starfield::kFar, 0.35, 1.0);
    cr->set_source_rgb(0.75 * glow, 0.82 * glow, 0.95 * glow);
    cr->arc(shot.x, shot.y, shot.size, 0, 2.0 * M_PI);
    cr->fill();
  }

  if (world_.warping() && world_.lost() == Lose::None) {
    const double progress = 1.0 - std::clamp(world_.warp_left() / World::kWarpTime, 0.0, 1.0);
    cr->set_source_rgba(0.18, 0.32, 0.62, 0.28);
    cr->paint();
    const double cx = width * 0.5;
    const double cy = height * 0.48;
    for (int ring = 0; ring < 8; ++ring) {
      const double t = std::fmod(progress * 1.6 + ring * 0.12, 1.0);
      const double radius = 18.0 + t * std::min(width, height) * 0.55;
      cr->set_source_rgba(0.55, 0.78, 1.0, 0.55 * (1.0 - t));
      cr->set_line_width(2.0);
      cr->arc(cx, cy, radius, 0, 2.0 * M_PI);
      cr->stroke();
    }
    cr->set_source_rgba(0.75, 0.88, 1.0, 0.70);
    cr->set_line_width(1.4);
    for (int spoke = 0; spoke < 12; ++spoke) {
      const double angle = spoke * (M_PI / 6.0) + progress * 0.8;
      cr->move_to(cx + std::cos(angle) * 16.0, cy + std::sin(angle) * 16.0);
      cr->line_to(cx + std::cos(angle) * std::min(width, height) * 0.48,
                  cy + std::sin(angle) * std::min(width, height) * 0.48);
      cr->stroke();
    }
  } else if (battle_.over_world()) {
    paint_world_horizon(cr, width, height, world_.place_name());
  } else if (world_.location() >= World::kFirstStation && world_.body(world_.location()).alive) {
    paint_station_harbour(cr, width, height);
  }

  if (!world_.warping()) {
    for (const Pulse& pulse : battle_.pulses()) {
      if (!pulse.live || pulse.z < Starfield::kNear)
        continue;
      Star mark;
      mark.x = pulse.x;
      mark.y = pulse.y;
      mark.z = pulse.z;
      const ScreenStar shot = battle_.starfield().project(mark, width, height);
      if (shot.x < -8 || shot.y < -8 || shot.x >= width + 8 || shot.y >= height + 8)
        continue;
      const double len = std::clamp(22.0 / pulse.z, 5.0, 16.0);
      if (pulse.misfire)
        cr->set_source_rgb(0.98, 0.48, 0.22);
      else if (pulse.ion)
        cr->set_source_rgb(0.72, 0.48, 0.98);
      else
        cr->set_source_rgb(0.62, 0.98, 0.90);
      cr->set_line_width(2.6);
      cr->move_to(shot.x - 5.0, shot.y + len * 0.40);
      cr->line_to(shot.x - 5.0, shot.y - len * 0.60);
      cr->move_to(shot.x + 5.0, shot.y + len * 0.40);
      cr->line_to(shot.x + 5.0, shot.y - len * 0.60);
      cr->stroke();
    }

    for (const Bolt& bolt : battle_.bolts()) {
      if (!bolt.live || bolt.z < Starfield::kNear)
        continue;
      Star mark;
      mark.x = bolt.x;
      mark.y = bolt.y;
      mark.z = bolt.z;
      const ScreenStar shot = battle_.starfield().project(mark, width, height);
      const double radius = std::clamp(10.0 / bolt.z, 3.4, 8.0);
      if (bolt.age < 0.14) {
        const double burst = radius * (2.6 - bolt.age * 8.0);
        cr->set_source_rgba(1.0, 0.78, 0.28, 0.80);
        cr->arc(shot.x, shot.y, burst, 0, 2.0 * M_PI);
        cr->fill();
        cr->set_source_rgba(1.0, 0.94, 0.62, 0.90);
        cr->set_line_width(1.6);
        for (int spoke = 0; spoke < 6; ++spoke) {
          const double angle = spoke * (M_PI / 3.0);
          cr->move_to(shot.x, shot.y);
          cr->line_to(shot.x + std::cos(angle) * burst * 1.15,
                      shot.y + std::sin(angle) * burst * 1.15);
          cr->stroke();
        }
      }
      cr->set_source_rgb(1.0, 0.38, 0.18);
      cr->arc(shot.x, shot.y, radius, 0, 2.0 * M_PI);
      cr->fill();
      cr->set_source_rgb(1.0, 0.92, 0.58);
      cr->arc(shot.x, shot.y, radius * 0.42, 0, 2.0 * M_PI);
      cr->fill();
    }

    for (const Raider& raider : battle_.raiders()) {
      if (!raider.alive || raider.z < Starfield::kNear)
        continue;
      if (!world_.scanner_ok() && raider.z > 4.2)
        continue;
      Star mark;
      mark.x = raider.x;
      mark.y = raider.y;
      mark.z = raider.z;
      const ScreenStar shot = battle_.starfield().project(mark, width, height);
      if (shot.x < -20 || shot.y < -20 || shot.x >= width + 20 || shot.y >= height + 20)
        continue;
      const double size = std::clamp(26.0 / raider.z, 6.0, 20.0);
      paint_raider_ship(cr, shot.x, shot.y, size);
    }

    for (const Saucer& saucer : battle_.saucers()) {
      if (!saucer.alive || saucer.z < Starfield::kNear)
        continue;
      Star mark;
      mark.x = saucer.x;
      mark.y = saucer.y;
      mark.z = saucer.z;
      const ScreenStar shot = battle_.starfield().project(mark, width, height);
      const double size = std::clamp(30.0 / saucer.z, 8.0, 22.0);
      paint_saucer_ship(cr, shot.x, shot.y, size, saucer.shields_up);
      if (saucer.hull < Battle::kSaucerHull) {
        cr->set_source_rgb(0.18, 0.16, 0.14);
        cr->set_line_width(1.4);
        cr->move_to(shot.x - size * 0.28, shot.y - size * 0.10);
        cr->line_to(shot.x + size * 0.22, shot.y + size * 0.16);
        cr->stroke();
      }
    }

    if (battle_.command_alive() && battle_.command().z >= Starfield::kNear) {
      Star mark;
      mark.x = battle_.command().x;
      mark.y = battle_.command().y;
      mark.z = battle_.command().z;
      const ScreenStar shot = battle_.starfield().project(mark, width, height);
      const double size = std::clamp(42.0 / battle_.command().z, 10.0, 28.0);
      paint_command_ship(cr, shot.x, shot.y, size, battle_.command().age);
    }
  }

  const double cx = width * 0.5;
  const double cy = height * 0.5;
  cr->set_source_rgb(0.85, 0.90, 0.70);
  cr->set_line_width(1.4);
  if (battle_.bomb_sight()) {
    cr->move_to(cx - 10, cy);
    cr->line_to(cx + 10, cy);
    cr->move_to(cx, cy - 10);
    cr->line_to(cx, cy + 10);
    cr->stroke();
  } else {
    cr->arc(cx, cy, 11.0, 0, 2.0 * M_PI);
    cr->stroke();
    cr->move_to(cx - 18, cy);
    cr->line_to(cx - 8, cy);
    cr->move_to(cx + 8, cy);
    cr->line_to(cx + 18, cy);
    cr->move_to(cx, cy - 18);
    cr->line_to(cx, cy - 8);
    cr->move_to(cx, cy + 8);
    cr->line_to(cx, cy + 18);
    cr->stroke();
  }

  if (world_.lost() != Lose::None) {
    cr->set_source_rgba(0.02, 0.03, 0.06, 0.88);
    cr->paint();
    cr->select_font_face("Sans", Cairo::FONT_SLANT_NORMAL, Cairo::FONT_WEIGHT_BOLD);
    cr->set_font_size(28);
    cr->set_source_rgb(0.95, 0.82, 0.35);
    const std::string lose = world_.lose_message();
    Cairo::TextExtents lose_ext;
    cr->get_text_extents(lose, lose_ext);
    cr->move_to((width - lose_ext.width) * 0.5, height * 0.42);
    cr->show_text(lose);
    cr->set_font_size(16);
    cr->set_source_rgb(0.90, 0.93, 0.86);
    const std::string rank = world_.rank();
    Cairo::TextExtents rank_ext;
    cr->get_text_extents(rank, rank_ext);
    cr->move_to((width - rank_ext.width) * 0.5, height * 0.42 + 32);
    cr->show_text(rank);
    const char* again = "F2  NEW RUN";
    Cairo::TextExtents again_ext;
    cr->get_text_extents(again, again_ext);
    cr->move_to((width - again_ext.width) * 0.5, height * 0.42 + 58);
    cr->show_text(again);
  }
}

void Playfield::paint_chart(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  set_rgb(cr, 0.03, 0.05, 0.10);
  cr->paint();

  const ChartMap map = chart_map(width, height);

  cr->set_source_rgba(0.45, 0.58, 0.78, 0.55);
  cr->set_line_width(1.0);
  for (int i = 1; i <= 3; ++i) {
    cr->arc(map.cx, map.cy, world_.body(i).orbit_r * map.scale, 0, 2.0 * M_PI);
    cr->stroke();
  }
  cr->arc(map.cx, map.cy, World::kStationOrbit * map.scale, 0, 2.0 * M_PI);
  cr->stroke();

  double vx = 0;
  double vy = 0;
  chart_xy(map, world_.body_pos(World::kVale), vx, vy);
  cr->set_source_rgba(0.40, 0.55, 0.48, 0.55);
  cr->arc(vx, vy, world_.body(4).orbit_r * map.scale, 0, 2.0 * M_PI);
  cr->stroke();

  double hx = 0;
  double hy = 0;
  chart_xy(map, {}, hx, hy);
  cr->set_source_rgb(0.95, 0.82, 0.35);
  cr->arc(hx, hy, 7.0, 0, 2.0 * M_PI);
  cr->fill();

  cr->select_font_face("Sans", Cairo::FONT_SLANT_NORMAL, Cairo::FONT_WEIGHT_NORMAL);
  cr->set_font_size(11);
  for (int i = 1; i < static_cast<int>(world_.bodies().size()); ++i) {
    const Body& body = world_.body(i);
    double x = 0;
    double y = 0;
    chart_xy(map, world_.body_pos(i), x, y);
    double r = 0;
    double g = 0;
    double b = 0;
    body_colour(body.kind, body.name, r, g, b);
    if (body.kind == BodyKind::Station && !body.alive) {
      cr->set_source_rgb(0.42, 0.44, 0.40);
      cr->set_line_width(1.2);
      cr->rectangle(x - 4.0, y - 4.0, 8.0, 8.0);
      cr->stroke();
      cr->move_to(x - 4.0, y - 4.0);
      cr->line_to(x + 4.0, y + 4.0);
      cr->move_to(x + 4.0, y - 4.0);
      cr->line_to(x - 4.0, y + 4.0);
      cr->stroke();
    } else if (body.kind == BodyKind::Station) {
      cr->set_source_rgb(r, g, b);
      cr->rectangle(x - 5.0, y - 4.0, 10.0, 8.0);
      cr->fill();
      cr->set_line_width(1.2);
      cr->rectangle(x - 8.0, y - 7.0, 16.0, 14.0);
      cr->stroke();
    } else {
      const double radius = body.kind == BodyKind::Moon ? 3.5 : 6.0;
      paint_chart_world(cr, x, y, radius, body);
    }
  }

  if (world_.radio()) {
    for (int i = 0; i < static_cast<int>(world_.groups().size()); ++i) {
      const Group* group = world_.group_at(i);
      if (group == nullptr)
        continue;
      double gx = 0;
      double gy = 0;
      chart_xy(map, world_.group_pos(i), gx, gy);
      if (group->attacking) {
        gx += 11.0;
        gy -= 11.0;
      }
      cr->set_source_rgb(0.92, 0.32, 0.28);
      for (int n = 0; n < 4; ++n) {
        const double ox = (n % 2 == 0) ? -5.0 : 5.0;
        const double oy = (n < 2) ? -5.0 : 5.0;
        cr->arc(gx + ox, gy + oy, 2.8, 0, 2.0 * M_PI);
        cr->fill();
      }
      cr->set_source_rgb(0.98, 0.72, 0.42);
      cr->set_font_size(10);
      const std::string tag = "G" + std::to_string(group->id);
      cr->move_to(gx + 10.0, gy - 8.0);
      cr->show_text(tag);
      cr->set_font_size(11);
    }
  }

  double cutter_x = 0;
  double cutter_y = 0;
  double cursor_x = 0;
  double cursor_y = 0;
  chart_xy(map, world_.cutter(), cutter_x, cutter_y);
  chart_xy(map, world_.cursor(), cursor_x, cursor_y);

  cr->set_source_rgb(0.90, 0.55, 0.28);
  cr->set_line_width(1.6);
  cr->move_to(cutter_x, cutter_y - 7);
  cr->line_to(cutter_x + 6, cutter_y + 5);
  cr->line_to(cutter_x - 6, cutter_y + 5);
  cr->close_path();
  cr->stroke();

  cr->set_source_rgba(0.85, 0.88, 0.70, 0.90);
  cr->set_dash(std::vector<double>{4.0, 4.0}, 0);
  cr->set_line_width(1.2);
  cr->move_to(cutter_x, cutter_y);
  cr->line_to(cursor_x, cursor_y);
  cr->stroke();
  cr->unset_dash();

  cr->set_source_rgb(0.90, 0.93, 0.86);
  cr->arc(cursor_x, cursor_y, 3.0, 0, 2.0 * M_PI);
  cr->fill();

  if (world_.circled() >= 0) {
    double tx = 0;
    double ty = 0;
    chart_xy(map, world_.body_pos(world_.circled()), tx, ty);
    cr->set_source_rgb(0.95, 0.82, 0.35);
    cr->set_line_width(1.6);
    cr->arc(tx, ty, 12.0, 0, 2.0 * M_PI);
    cr->stroke();
  } else if (world_.circled_group() >= 0) {
    double tx = 0;
    double ty = 0;
    chart_xy(map, world_.group_pos(world_.circled_group()), tx, ty);
    cr->set_source_rgb(0.95, 0.82, 0.35);
    cr->set_line_width(1.6);
    cr->arc(tx, ty, 12.0, 0, 2.0 * M_PI);
    cr->stroke();
  }

  cr->select_font_face("Sans", Cairo::FONT_SLANT_NORMAL, Cairo::FONT_WEIGHT_NORMAL);
  cr->set_font_size(11);
  std::vector<LabelBox> taken;

  auto obstacles_for = [&](int skip) {
    std::vector<LabelBox> obstacles;
    obstacles.push_back(body_box(map.cx, map.cy, 10.0));
    for (int j = 1; j < static_cast<int>(world_.bodies().size()); ++j) {
      if (j == skip)
        continue;
      double x = 0;
      double y = 0;
      chart_xy(map, world_.body_pos(j), x, y);
      const double radius = world_.body(j).kind == BodyKind::Moon ? 8.0 : 12.0;
      obstacles.push_back(body_box(x, y, radius));
    }
    for (const LabelBox& box : taken)
      obstacles.push_back(box);
    return obstacles;
  };

  auto paint_default = [&](int i, double lx, double ly) {
    const Body& body = world_.body(i);
    double x = 0;
    double y = 0;
    chart_xy(map, world_.body_pos(i), x, y);
    Cairo::TextExtents extents;
    cr->get_text_extents(body.name, extents);
    const std::vector<LabelBox> obstacles = obstacles_for(i);
    LabelSpot spot;
    spot.lx = lx;
    spot.ly = ly;
    spot.box = text_box(lx, ly, extents);
    if (hits_any(spot.box, obstacles))
      spot = choose_spot(x, y, extents, x - map.cx, y - map.cy, obstacles);
    if (body.kind == BodyKind::Station && !body.alive)
      cr->set_source_rgb(0.52, 0.54, 0.50);
    else
      cr->set_source_rgb(0.78, 0.84, 0.92);
    draw_spot(cr, spot, body.name);
    taken.push_back(spot.box);
  };

  for (int i = 1; i < static_cast<int>(world_.bodies().size()); ++i) {
    const Body& body = world_.body(i);
    if (body.kind == BodyKind::Moon || moon_of(world_, i) >= 0)
      continue;
    double x = 0;
    double y = 0;
    chart_xy(map, world_.body_pos(i), x, y);
    if (body.kind == BodyKind::Station)
      paint_default(i, x + 8.0, y + 4.0);
    else
      paint_default(i, x - 10.0, y - 10.0);
  }

  const int moon = moon_of(world_, World::kVale);
  if (moon >= 0) {
    double vx = 0;
    double vy = 0;
    double mx = 0;
    double my = 0;
    chart_xy(map, world_.body_pos(World::kVale), vx, vy);
    chart_xy(map, world_.body_pos(moon), mx, my);
    Cairo::TextExtents moon_ext;
    Cairo::TextExtents vale_ext;
    cr->get_text_extents(world_.body(moon).name, moon_ext);
    cr->get_text_extents(world_.body(World::kVale).name, vale_ext);
    cr->set_source_rgb(0.78, 0.84, 0.92);
    const LabelSpot moon_spot =
        choose_spot(mx, my, moon_ext, mx - vx, my - vy, obstacles_for(moon));
    draw_spot(cr, moon_spot, world_.body(moon).name);
    taken.push_back(moon_spot.box);
    const LabelSpot vale_spot =
        choose_spot(vx, vy, vale_ext, vx - mx, vy - my, obstacles_for(World::kVale));
    draw_spot(cr, vale_spot, world_.body(World::kVale).name);
  }

  cr->set_source_rgb(0.78, 0.84, 0.92);
  cr->set_font_size(13);
  cr->move_to(16, 56);
  cr->show_text("HELIOS  —  SYSTEM CHART");
  cr->move_to(16, height - 48);
  cr->show_text(world_.chart_readout());
}

void Playfield::paint_hud(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  cr->set_source_rgba(0.05, 0.07, 0.10, 0.82);
  cr->rectangle(0, 0, width, 36);
  cr->fill();
  cr->rectangle(0, height - 34, width, 34);
  cr->fill();

  cr->select_font_face("Sans", Cairo::FONT_SLANT_NORMAL, Cairo::FONT_WEIGHT_BOLD);
  cr->set_font_size(13);
  cr->set_source_rgb(0.90, 0.93, 0.86);
  char score_text[32];
  std::snprintf(score_text, sizeof(score_text), "SCORE %06d", world_.score());
  cr->move_to(12, 23);
  cr->show_text(score_text);

  const std::string message = hud_message();
  Cairo::TextExtents extents;
  cr->get_text_extents(message, extents);
  cr->move_to((width - extents.width) * 0.5, 23);
  cr->show_text(message);

  char high_text[32];
  std::snprintf(high_text, sizeof(high_text), "HIGH %06d", high_score_);
  cr->move_to(width - 128, 23);
  cr->show_text(high_text);

  const bool compact = width < 760;
  const double bar_w = compact ? 52.0 : 72.0;
  const double energy_bar_x = compact ? 58.0 : 68.0;
  const double hull_label_x = energy_bar_x + bar_w + (compact ? 8.0 : 10.0);
  const double hull_bar_x = compact ? 168.0 : 186.0;

  cr->set_font_size(compact ? 11 : 12);
  cr->move_to(12, height - 13);
  cr->show_text("ENERGY");
  cr->set_source_rgb(0.18, 0.22, 0.20);
  cr->rectangle(energy_bar_x, height - 24, bar_w, 10);
  cr->fill();
  const double energy_w = bar_w * (world_.energy() / World::kMaxEnergy);
  if (world_.energy() <= World::kEnergyLow)
    cr->set_source_rgb(0.90, 0.42, 0.18);
  else
    cr->set_source_rgb(0.25, 0.72, 0.38);
  cr->rectangle(energy_bar_x, height - 24, energy_w, 10);
  cr->fill();

  cr->set_source_rgb(0.90, 0.93, 0.86);
  cr->move_to(hull_label_x, height - 13);
  cr->show_text("HULL");
  cr->set_source_rgb(0.18, 0.22, 0.20);
  cr->rectangle(hull_bar_x, height - 24, bar_w, 10);
  cr->fill();
  const double hull_frac = std::clamp(world_.hull() / World::kMaxHull, 0.0, 1.0);
  const double hull_w = bar_w * hull_frac;
  if (hull_frac < 0.30)
    cr->set_source_rgb(0.90, 0.28, 0.22);
  else
    cr->set_source_rgb(0.82, 0.58, 0.24);
  cr->rectangle(hull_bar_x, height - 24, hull_w, 10);
  cr->fill();

  cr->set_source_rgb(0.90, 0.93, 0.86);
  char speed_text[16];
  std::snprintf(speed_text, sizeof(speed_text), "SPD %.1f", battle_.speed());
  const double speed_x = hull_bar_x + bar_w + (compact ? 8.0 : 10.0);
  cr->move_to(speed_x, height - 13);
  cr->show_text(speed_text);
  Cairo::TextExtents speed_ext;
  cr->get_text_extents(speed_text, speed_ext);

  const char* weapon = battle_.bomb_sight() ? "BOMB" : (battle_.ion_cannon() ? "ION" : "PULSE");
  const double weapon_x = speed_x + speed_ext.width + (compact ? 8.0 : 12.0);
  cr->move_to(weapon_x, height - 13);
  cr->show_text(weapon);
  Cairo::TextExtents weapon_ext;
  cr->get_text_extents(weapon, weapon_ext);
  const double heat_label_x = weapon_x + weapon_ext.width + (compact ? 8.0 : 12.0);
  cr->move_to(heat_label_x, height - 13);
  cr->show_text("HEAT");
  Cairo::TextExtents heat_ext;
  cr->get_text_extents("HEAT", heat_ext);
  const double heat_bar_w = compact ? 48.0 : 70.0;
  const double heat_bar_x = heat_label_x + heat_ext.width + 6;
  cr->set_source_rgb(0.18, 0.22, 0.20);
  cr->rectangle(heat_bar_x, height - 24, heat_bar_w, 10);
  cr->fill();
  cr->set_source_rgb(0.55, 0.58, 0.48);
  cr->set_line_width(1.0);
  cr->rectangle(heat_bar_x, height - 24, heat_bar_w, 10);
  cr->stroke();
  const double heat = std::clamp(battle_.heat(), 0.0, 1.0);
  if (battle_.overheated())
    cr->set_source_rgb(0.90, 0.28, 0.22);
  else if (heat > 0.70)
    cr->set_source_rgb(0.92, 0.62, 0.22);
  else
    cr->set_source_rgb(0.85, 0.78, 0.32);
  cr->rectangle(heat_bar_x, height - 24, heat_bar_w * heat, 10);
  cr->fill();

  cr->set_source_rgb(0.90, 0.93, 0.86);
  const char* shields =
      battle_.shields() ? (compact ? "SHLD" : "SHIELDS") : (compact ? "SHLD OFF" : "SHIELDS OFF");
  const double shield_x = heat_bar_x + heat_bar_w + (compact ? 8.0 : 12.0);
  cr->move_to(shield_x, height - 13);
  cr->show_text(shields);
  Cairo::TextExtents shield_ext;
  cr->get_text_extents(shields, shield_ext);
  cr->move_to(shield_x + shield_ext.width + (compact ? 8.0 : 12.0), height - 13);
  if (!world_.radio()) {
    cr->show_text(compact ? "RADIO" : "RADIO OUT");
  } else if (battle_.scanner_systems()) {
    std::string systems = "SYS";
    systems += world_.engines_ok() ? " E" : " e";
    systems += world_.weapons_ok() ? " W" : " w";
    systems += world_.scanner_ok() ? " S" : " s";
    systems += world_.radio() ? " R" : " r";
    cr->show_text(systems);
  } else {
    cr->show_text(compact ? "TGT" : "TARGETS");
  }
}

void Playfield::paint_start(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  if (!awaiting_start_ || world_.lost() != Lose::None)
    return;
  cr->set_source_rgba(0.02, 0.03, 0.06, 0.55);
  cr->paint();
  cr->select_font_face("Sans", Cairo::FONT_SLANT_NORMAL, Cairo::FONT_WEIGHT_BOLD);
  cr->set_font_size(28);
  cr->set_source_rgb(0.95, 0.82, 0.35);
  const char* prompt = "PRESS F2 TO PLAY";
  Cairo::TextExtents prompt_ext;
  cr->get_text_extents(prompt, prompt_ext);
  cr->move_to((width - prompt_ext.width) * 0.5, height * 0.48);
  cr->show_text(prompt);
}

void Playfield::paint_flash(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  if (flash_left_ <= 0.0)
    return;
  const double fade = std::clamp(flash_left_ / kFlashTime, 0.0, 1.0);
  if (flash_hull_)
    cr->set_source_rgba(0.94, 0.10, 0.08, 0.58 * fade);
  else
    cr->set_source_rgba(0.18, 0.78, 0.94, 0.40 * fade);
  cr->rectangle(0, 0, width, height);
  cr->fill();
}

bool Playfield::on_key_press_event(GdkEventKey* event)
{
  switch (event->keyval) {
    case GDK_KEY_Left:
      left_ = true;
      apply_held_keys();
      return true;
    case GDK_KEY_Right:
      right_ = true;
      apply_held_keys();
      return true;
    case GDK_KEY_Up:
      up_ = true;
      apply_held_keys();
      return true;
    case GDK_KEY_Down:
      down_ = true;
      apply_held_keys();
      return true;
    case GDK_KEY_space:
      if (!world_.warping() && world_.lost() == Lose::None) {
        battle_.toggle_view();
        apply_held_keys();
        notify();
      }
      return true;
    case GDK_KEY_p:
    case GDK_KEY_P:
      toggle_pause();
      return true;
    case GDK_KEY_s:
    case GDK_KEY_S:
      battle_.toggle_shields();
      notify();
      return true;
    case GDK_KEY_t:
    case GDK_KEY_T:
      battle_.cycle_scanner();
      notify();
      return true;
    case GDK_KEY_w:
    case GDK_KEY_W:
      if (battle_.view() == View::Cockpit)
        battle_.cycle_weapon();
      notify();
      return true;
    case GDK_KEY_Control_L:
      ctrl_held_ = true;
      if (world_.lost() == Lose::None)
        fire();
      return true;
    case GDK_KEY_m:
    case GDK_KEY_M:
      toggle_mute();
      return true;
    case GDK_KEY_F2:
      new_run();
      return true;
    default:
      return false;
  }
}

bool Playfield::on_key_release_event(GdkEventKey* event)
{
  switch (event->keyval) {
    case GDK_KEY_Left:
      left_ = false;
      apply_held_keys();
      return true;
    case GDK_KEY_Right:
      right_ = false;
      apply_held_keys();
      return true;
    case GDK_KEY_Up:
      up_ = false;
      apply_held_keys();
      return true;
    case GDK_KEY_Down:
      down_ = false;
      apply_held_keys();
      return true;
    case GDK_KEY_Control_L:
      ctrl_held_ = false;
      if (!joystick_.fire())
        battle_.set_fire_held(false);
      return true;
    default:
      return false;
  }
}

bool Playfield::on_button_press_event(GdkEventButton* event)
{
  grab_focus();
  return event != nullptr;
}

}  // namespace space_patrol
