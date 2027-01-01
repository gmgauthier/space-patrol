/* SPDX-License-Identifier: Unlicense */

#include "battle.hpp"

#include <algorithm>

namespace space_patrol {

void Battle::reset(std::uint32_t seed)
{
  stars_.reset(seed);
  view_ = View::Cockpit;
  paused_ = false;
  over_world_ = true;
  shields_ = true;
  scanner_systems_ = false;
  bomb_sight_ = false;
  yaw_input_ = 0;
  speed_input_ = 0;
  climb_input_ = 0;
  speed_ = kCruise;
  climb_ = 0;
  place_ = "VALE";
  refresh_message();
}

void Battle::tick(double dt)
{
  if (paused_ || dt <= 0.0)
    return;

  if (over_world_) {
    speed_ = std::clamp(speed_ + speed_input_ * kSpeedStep * dt, kMinSpeed, kMaxSpeed);
    climb_ = 0;
  } else {
    climb_ = climb_input_ * kClimbRate;
  }

  const double yaw_rate = yaw_input_ * kYawRate;
  const double climb_rate = over_world_ ? 0.0 : climb_;
  stars_.tick(dt, speed_, yaw_rate, climb_rate);
}

void Battle::set_yaw_input(int dir)
{
  yaw_input_ = dir < 0 ? -1 : (dir > 0 ? 1 : 0);
}

void Battle::set_speed_input(int dir)
{
  speed_input_ = dir < 0 ? -1 : (dir > 0 ? 1 : 0);
}

void Battle::set_climb_input(int dir)
{
  climb_input_ = dir < 0 ? -1 : (dir > 0 ? 1 : 0);
}

void Battle::set_paused(bool paused)
{
  paused_ = paused;
  refresh_message();
}

void Battle::toggle_pause()
{
  set_paused(!paused_);
}

void Battle::set_view(View view)
{
  view_ = view;
  refresh_message();
}

void Battle::toggle_view()
{
  set_view(view_ == View::Cockpit ? View::Chart : View::Cockpit);
}

void Battle::set_over_world(bool over_world)
{
  over_world_ = over_world;
  if (over_world_)
    climb_ = 0;
  refresh_message();
}

void Battle::set_place_name(const std::string& name)
{
  place_ = name;
  refresh_message();
}

void Battle::set_shields(bool on)
{
  shields_ = on;
  refresh_message();
}

void Battle::toggle_shields()
{
  set_shields(!shields_);
}

void Battle::cycle_scanner()
{
  scanner_systems_ = !scanner_systems_;
  refresh_message();
}

void Battle::cycle_weapon()
{
  bomb_sight_ = !bomb_sight_;
  refresh_message();
}

void Battle::note_fire()
{
  /* Cockpit fire stays a no-op until the first fight. */
}

void Battle::refresh_message()
{
  if (paused_) {
    message_ = "GAME PAUSED";
    return;
  }
  if (view_ == View::Chart) {
    message_ = "SYSTEM CHART";
    return;
  }
  if (bomb_sight_) {
    message_ = "BOMB SIGHT";
    return;
  }
  if (!shields_) {
    message_ = "SHIELDS DOWN";
    return;
  }
  if (scanner_systems_) {
    message_ = "SHIP SYSTEMS";
    return;
  }
  if (over_world_)
    message_ = "ORBIT " + place_;
  else
    message_ = "OPEN SPACE";
}

}  // namespace space_patrol
