/* SPDX-License-Identifier: Unlicense */

#include "playfield.hpp"

#include <gdk/gdkkeysyms.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace space_patrol {
namespace {

void set_rgb(const Cairo::RefPtr<Cairo::Context>& cr, double r, double g, double b)
{
  cr->set_source_rgb(r, g, b);
}

}  // namespace

Playfield::Playfield()
{
  set_can_focus(true);
  add_events(Gdk::KEY_PRESS_MASK | Gdk::KEY_RELEASE_MASK | Gdk::BUTTON_PRESS_MASK);
  set_size_request(640, 420);
  battle_.reset(1);
}

void Playfield::reset()
{
  left_ = right_ = up_ = down_ = false;
  battle_.reset(1);
  apply_held_keys();
  notify();
}

void Playfield::tick(double dt)
{
  battle_.tick(dt);
  queue_draw();
}

void Playfield::toggle_pause()
{
  battle_.toggle_pause();
  notify();
}

void Playfield::new_run()
{
  reset();
  grab_focus();
}

void Playfield::apply_held_keys()
{
  const int yaw = (right_ ? 1 : 0) - (left_ ? 1 : 0);
  const int vert = (up_ ? 1 : 0) - (down_ ? 1 : 0);
  battle_.set_yaw_input(yaw);
  if (battle_.over_world()) {
    battle_.set_speed_input(vert);
    battle_.set_climb_input(0);
  } else {
    battle_.set_speed_input(0);
    battle_.set_climb_input(vert);
  }
}

void Playfield::notify()
{
  queue_draw();
  changed_.emit();
}

bool Playfield::on_draw(const Cairo::RefPtr<Cairo::Context>& cr)
{
  const int width = get_allocated_width();
  const int height = get_allocated_height();
  if (battle_.view() == View::Chart)
    paint_chart(cr, width, height);
  else
    paint_cockpit(cr, width, height);
  paint_hud(cr, width, height);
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

  const double horizon = height * 0.72;
  cr->set_source_rgb(0.10, 0.28, 0.22);
  cr->rectangle(0, horizon, width, height - horizon);
  cr->fill();
  cr->set_source_rgb(0.18, 0.46, 0.34);
  cr->set_line_width(2.0);
  cr->move_to(0, horizon);
  cr->curve_to(width * 0.35, horizon - 18, width * 0.65, horizon - 18, width, horizon);
  cr->stroke();

  const double cx = width * 0.5;
  const double cy = height * 0.46;
  cr->set_source_rgb(0.85, 0.90, 0.70);
  cr->set_line_width(1.4);
  if (battle_.bomb_sight()) {
    cr->move_to(cx - 10, cy);
    cr->line_to(cx + 10, cy);
    cr->move_to(cx, cy - 10);
    cr->line_to(cx, cy + 10);
    cr->stroke();
  } else {
    cr->rectangle(cx - 16, cy - 12, 10, 24);
    cr->rectangle(cx + 6, cy - 12, 10, 24);
    cr->stroke();
  }
}

void Playfield::paint_chart(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  set_rgb(cr, 0.03, 0.05, 0.10);
  cr->paint();

  const double cx = width * 0.5;
  const double cy = height * 0.48;
  cr->set_source_rgb(0.95, 0.82, 0.35);
  cr->arc(cx, cy, 7.0, 0, 2.0 * M_PI);
  cr->fill();

  cr->set_source_rgba(0.45, 0.58, 0.78, 0.55);
  cr->set_line_width(1.0);
  for (double r : {48.0, 86.0, 124.0, 162.0}) {
    cr->arc(cx, cy, r, 0, 2.0 * M_PI);
    cr->stroke();
  }

  cr->set_source_rgb(0.70, 0.78, 0.90);
  cr->move_to(cx - 8, cy);
  cr->line_to(cx + 8, cy);
  cr->move_to(cx, cy - 8);
  cr->line_to(cx, cy + 8);
  cr->stroke();

  cr->set_source_rgb(0.78, 0.84, 0.92);
  cr->select_font_face("Sans", Cairo::FONT_SLANT_NORMAL, Cairo::FONT_WEIGHT_NORMAL);
  cr->set_font_size(13);
  cr->move_to(16, 56);
  cr->show_text("HELIOS  —  SYSTEM CHART");
  cr->move_to(16, height - 48);
  cr->show_text("NO TARGET");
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
  cr->move_to(12, 23);
  cr->show_text("SCORE 000000");

  const std::string message = battle_.message();
  Cairo::TextExtents extents;
  cr->get_text_extents(message, extents);
  cr->move_to((width - extents.width) * 0.5, 23);
  cr->show_text(message);

  cr->move_to(width - 128, 23);
  cr->show_text("HIGH 000000");

  cr->set_font_size(12);
  cr->move_to(12, height - 13);
  cr->show_text("ENERGY");
  cr->set_source_rgb(0.25, 0.72, 0.38);
  cr->rectangle(68, height - 24, 90, 10);
  cr->fill();

  cr->set_source_rgb(0.90, 0.93, 0.86);
  cr->move_to(176, height - 13);
  cr->show_text(battle_.bomb_sight() ? "BOMB" : "PULSE");
  cr->move_to(236, height - 13);
  cr->show_text(battle_.shields() ? "SHIELDS" : "SHIELDS OFF");
  cr->move_to(340, height - 13);
  cr->show_text(battle_.scanner_systems() ? "SYSTEMS" : "TARGETS");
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
      battle_.toggle_view();
      notify();
      return true;
    case GDK_KEY_p:
    case GDK_KEY_P:
      battle_.toggle_pause();
      notify();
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
      battle_.cycle_weapon();
      notify();
      return true;
    case GDK_KEY_Control_L:
      battle_.note_fire();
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
