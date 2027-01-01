/* SPDX-License-Identifier: Unlicense */

#include "battle.hpp"

#include <algorithm>
#include <cmath>

namespace space_patrol {

void Battle::reset(std::uint32_t seed)
{
  stars_.reset(seed);
  seed_ = seed == 0 ? 1u : seed;
  view_ = View::Cockpit;
  paused_ = false;
  over_world_ = true;
  shields_ = true;
  scanner_systems_ = false;
  bomb_sight_ = false;
  fire_held_ = false;
  overheated_ = false;
  pack_cleared_ = false;
  yaw_input_ = 0;
  speed_input_ = 0;
  climb_input_ = 0;
  hits_ = 0;
  misses_ = 0;
  speed_ = kCruise;
  climb_ = 0;
  heat_ = 0;
  shot_wait_ = 0;
  place_ = "VALE";
  pulses_.clear();
  spawn_opening_pack();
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
  tick_fight(dt, yaw_rate, climb_rate);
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
  if (paused_)
    fire_held_ = false;
  refresh_message();
}

void Battle::toggle_pause()
{
  set_paused(!paused_);
}

void Battle::set_view(View view)
{
  view_ = view;
  if (view_ == View::Chart)
    fire_held_ = false;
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

void Battle::set_fire_held(bool held)
{
  fire_held_ = held && !paused_ && view_ == View::Cockpit;
}

void Battle::note_fire()
{
  try_fire();
  refresh_message();
}

void Battle::clear_raiders()
{
  raiders_.clear();
  pack_cleared_ = true;
  refresh_message();
}

void Battle::add_raider(double x, double y, double z)
{
  Raider raider;
  raider.x = x;
  raider.y = y;
  raider.z = std::max(z, Starfield::kNear + 0.05);
  raider.vx = 0;
  raider.vy = 0;
  raider.alive = true;
  raiders_.push_back(raider);
  pack_cleared_ = false;
  refresh_message();
}

int Battle::raiders_alive() const
{
  int live = 0;
  for (const Raider& raider : raiders_) {
    if (raider.alive)
      ++live;
  }
  return live;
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
  if (overheated_) {
    message_ = "LASERS HOT";
    return;
  }
  if (pack_cleared_) {
    message_ = "RAIDERS CLEAR";
    return;
  }
  if (over_world_)
    message_ = "ORBIT " + place_;
  else
    message_ = "OPEN SPACE";
}

void Battle::spawn_opening_pack()
{
  raiders_.clear();
  pack_cleared_ = false;
  for (int i = 0; i < kOpeningRaiders; ++i) {
    Raider raider;
    raider.x = (next_unit() * 2.0 - 1.0) * 1.6;
    raider.y = (next_unit() * 2.0 - 1.0) * 0.9;
    raider.z = 3.2 + next_unit() * 3.4;
    raider.vx = (next_unit() * 2.0 - 1.0) * 0.35;
    raider.vy = (next_unit() * 2.0 - 1.0) * 0.22;
    raider.alive = true;
    raiders_.push_back(raider);
  }
}

void Battle::try_fire()
{
  if (paused_ || view_ != View::Cockpit || bomb_sight_ || shot_wait_ > 0.0)
    return;

  Pulse pulse;
  pulse.x = 0;
  pulse.y = 0;
  pulse.z = Starfield::kNear + 0.08;
  pulse.live = true;
  pulse.misfire = overheated_;
  pulses_.push_back(pulse);

  heat_ = std::min(1.15, heat_ + kHeatShot);
  if (heat_ >= kOverheat)
    overheated_ = true;
  shot_wait_ = kShotGap;
}

void Battle::tick_fight(double dt, double yaw_rate, double climb_rate)
{
  heat_ = std::max(0.0, heat_ - kHeatCool * dt);
  if (overheated_ && heat_ <= kCoolReady)
    overheated_ = false;
  if (shot_wait_ > 0.0)
    shot_wait_ = std::max(0.0, shot_wait_ - dt);
  if (fire_held_)
    try_fire();

  for (Raider& raider : raiders_) {
    if (!raider.alive)
      continue;
    carry(raider.x, raider.y, raider.z, dt, yaw_rate, climb_rate);
    raider.x += raider.vx * dt;
    raider.y += raider.vy * dt;
    raider.z -= 0.55 * dt;
    if (raider.x > 2.4 || raider.x < -2.4)
      raider.vx = -raider.vx;
    if (raider.y > 1.3 || raider.y < -1.3)
      raider.vy = -raider.vy;
    if (raider.z < Starfield::kNear + 0.12)
      raider.z = Starfield::kFar - 0.4;
  }

  for (Pulse& pulse : pulses_) {
    if (!pulse.live)
      continue;
    carry(pulse.x, pulse.y, pulse.z, dt, yaw_rate, climb_rate);
    pulse.z += kShotSpeed * dt;
    if (pulse.misfire) {
      pulse.x += 0.55 * dt;
      pulse.y -= 0.35 * dt;
    }
    if (pulse.z > Starfield::kFar + 0.4) {
      pulse.live = false;
      if (!pulse.misfire)
        ++misses_;
      continue;
    }
    if (pulse.misfire)
      continue;
    for (Raider& raider : raiders_) {
      if (!raider.alive)
        continue;
      const double dx = pulse.x - raider.x;
      const double dy = pulse.y - raider.y;
      const double dz = pulse.z - raider.z;
      if (dx * dx + dy * dy + dz * dz <= kHitRadius * kHitRadius) {
        raider.alive = false;
        pulse.live = false;
        ++hits_;
        break;
      }
    }
  }

  pulses_.erase(std::remove_if(pulses_.begin(), pulses_.end(),
                               [](const Pulse& pulse) { return !pulse.live; }),
                pulses_.end());

  if (!pack_cleared_ && raiders_alive() == 0 && !raiders_.empty())
    pack_cleared_ = true;
  if (raiders_.empty())
    pack_cleared_ = true;

  refresh_message();
}

void Battle::carry(double& x, double& y, double& z, double dt, double yaw_rate,
                   double climb_rate) const
{
  x -= yaw_rate * dt * z;
  y -= climb_rate * dt;
  z -= speed_ * dt;
}

std::uint32_t Battle::next_u32()
{
  seed_ = seed_ * 1664525u + 1013904223u;
  return seed_;
}

double Battle::next_unit()
{
  return (next_u32() >> 8) * (1.0 / 16777216.0);
}

}  // namespace space_patrol
