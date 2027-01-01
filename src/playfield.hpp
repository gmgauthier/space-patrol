/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "battle.hpp"
#include "joystick.hpp"
#include "sound.hpp"
#include "world.hpp"

#include <gtkmm.h>
#include <string>

namespace space_patrol {

class Playfield : public Gtk::DrawingArea {
 public:
  Playfield();

  void reset();
  void tick(double dt);
  void toggle_pause();
  void new_run();
  bool awaiting_start() const
  {
    return awaiting_start_;
  }
  void set_high_score(int high_score);
  int high_score() const
  {
    return high_score_;
  }
  bool consume_high_score_changed();
  void paint_to(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);
  void set_joystick_device(const std::string& path);
  void feed_joystick_axis(int number, int value);
  void feed_joystick_button(int number, bool down);
  bool enable_sound();
  void set_muted(bool muted);
  void toggle_mute();
  bool muted() const
  {
    return muted_;
  }
  const Sound& sound() const
  {
    return sound_;
  }
  Sound& sound()
  {
    return sound_;
  }
  static constexpr double kFlashTime = 0.22;
  double flash_left() const
  {
    return flash_left_;
  }
  bool flash_hull() const
  {
    return flash_hull_;
  }

  Battle& battle()
  {
    return battle_;
  }
  const Battle& battle() const
  {
    return battle_;
  }
  World& world()
  {
    return world_;
  }
  const World& world() const
  {
    return world_;
  }

  sigc::signal<void()>& signal_changed()
  {
    return changed_;
  }

 protected:
  bool on_draw(const Cairo::RefPtr<Cairo::Context>& cr) override;
  bool on_key_press_event(GdkEventKey* event) override;
  bool on_key_release_event(GdkEventKey* event) override;
  bool on_button_press_event(GdkEventButton* event) override;

 private:
  void apply_held_keys();
  void fire();
  void arrive();
  void start_fight();
  void meet_here();
  void sync_campaign();
  void drive_sound();
  void paint_cockpit(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);
  void paint_chart(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);
  void paint_hud(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);
  void paint_flash(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);
  void paint_start(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);
  void decay_flash(double dt);
  void hold_for_start();
  void notify();
  std::string hud_message() const;

  World world_;
  Battle battle_;
  Joystick joystick_;
  Sound sound_;
  bool left_ = false;
  bool right_ = false;
  bool up_ = false;
  bool down_ = false;
  bool ctrl_held_ = false;
  bool joy_fire_was_ = false;
  int high_score_ = 0;
  bool high_score_changed_ = false;
  int fight_group_id_ = -1;
  bool lose_shown_ = false;
  bool sound_enabled_ = false;
  bool muted_ = false;
  bool game_over_played_ = false;
  bool warp_sound_played_ = false;
  int hull_hit_cues_ = 0;
  double flash_left_ = 0;
  bool flash_hull_ = false;
  bool awaiting_start_ = false;
  sigc::signal<void()> changed_;
};

}  // namespace space_patrol
