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
  campaign_ = false;
  engaged_ = false;
  wants_command_ = false;
  command_seen_ = false;
  ion_ = false;
  pending_saucers_ = 0;
  pending_command_hull_ = kCommandHull;
  engines_ok_ = true;
  weapons_ok_ = true;
  scanner_ok_ = true;
  yaw_input_ = 0;
  speed_input_ = 0;
  climb_input_ = 0;
  hits_ = 0;
  misses_ = 0;
  cutter_hits_ = 0;
  raider_kills_ = 0;
  saucer_kills_ = 0;
  command_kills_ = 0;
  pulse_cues_ = 0;
  ion_cues_ = 0;
  misfire_cues_ = 0;
  destroy_cues_ = 0;
  speed_ = kCruise;
  climb_ = 0;
  heat_ = 0;
  shot_wait_ = 0;
  enemy_wait_ = 0.8;
  place_ = "VALE";
  pulses_.clear();
  bolts_.clear();
  saucers_.clear();
  command_ = CommandShip{};
  spawn_opening_pack();
  refresh_message();
}

void Battle::tick(double dt)
{
  if (paused_ || dt <= 0.0)
    return;

  const double engine = engines_ok_ ? 1.0 : 0.35;
  if (over_world_) {
    speed_ = std::clamp(speed_ + speed_input_ * kSpeedStep * engine * dt, kMinSpeed, kMaxSpeed);
    climb_ = 0;
  } else {
    climb_ = climb_input_ * kClimbRate * engine;
  }

  const double yaw_rate = yaw_input_ * kYawRate * engine;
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
  if (view_ == View::Chart)
    return;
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

void Battle::set_engines_ok(bool ok)
{
  engines_ok_ = ok;
}

void Battle::set_weapons_ok(bool ok)
{
  weapons_ok_ = ok;
}

void Battle::set_scanner_ok(bool ok)
{
  scanner_ok_ = ok;
}

void Battle::clear_raiders()
{
  raiders_.clear();
  pack_cleared_ = saucers_alive() == 0 && !command_.alive;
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

void Battle::begin_fight(int raiders, int saucers, bool command, int command_hull)
{
  campaign_ = true;
  engaged_ = raiders > 0 || saucers > 0 || command;
  wants_command_ = command;
  command_seen_ = false;
  pending_saucers_ = std::max(0, saucers);
  pending_command_hull_ = command ? std::max(1, command_hull) : 0;
  pulses_.clear();
  bolts_.clear();
  hits_ = 0;
  misses_ = 0;
  cutter_hits_ = 0;
  raider_kills_ = 0;
  saucer_kills_ = 0;
  command_kills_ = 0;
  enemy_wait_ = 0.7;
  command_ = CommandShip{};
  spawn_raiders(std::max(0, raiders));
  saucers_.clear();
  if (raiders <= 0 && pending_saucers_ > 0) {
    spawn_saucers(pending_saucers_);
    pending_saucers_ = 0;
  }
  if (raiders <= 0 && saucers <= 0 && command)
    spawn_command();
  pack_cleared_ = fight_cleared();
  ion_ = raiders_alive() == 0 && (saucers_alive() > 0 || command_.alive);
  refresh_message();
}

void Battle::clear_fight()
{
  campaign_ = true;
  engaged_ = false;
  wants_command_ = false;
  command_seen_ = false;
  pending_saucers_ = 0;
  pending_command_hull_ = kCommandHull;
  raiders_.clear();
  saucers_.clear();
  pulses_.clear();
  bolts_.clear();
  command_ = CommandShip{};
  pack_cleared_ = false;
  ion_ = false;
  refresh_message();
}

int Battle::take_cutter_hits()
{
  const int hits = cutter_hits_;
  cutter_hits_ = 0;
  return hits;
}

int Battle::take_raider_kills()
{
  const int kills = raider_kills_;
  raider_kills_ = 0;
  return kills;
}

int Battle::take_saucer_kills()
{
  const int kills = saucer_kills_;
  saucer_kills_ = 0;
  return kills;
}

int Battle::take_command_kills()
{
  const int kills = command_kills_;
  command_kills_ = 0;
  return kills;
}

int Battle::take_pulse_cues()
{
  const int cues = pulse_cues_;
  pulse_cues_ = 0;
  return cues;
}

int Battle::take_ion_cues()
{
  const int cues = ion_cues_;
  ion_cues_ = 0;
  return cues;
}

int Battle::take_misfire_cues()
{
  const int cues = misfire_cues_;
  misfire_cues_ = 0;
  return cues;
}

int Battle::take_destroy_cues()
{
  const int cues = destroy_cues_;
  destroy_cues_ = 0;
  return cues;
}

bool Battle::fight_cleared() const
{
  return campaign_ && engaged_ && pending_saucers_ == 0 && raiders_alive() == 0 &&
         saucers_alive() == 0 && !command_.alive && (!wants_command_ || command_seen_);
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

int Battle::saucers_alive() const
{
  int live = 0;
  for (const Saucer& saucer : saucers_) {
    if (saucer.alive)
      ++live;
  }
  return live;
}

int Battle::saucers_left() const
{
  return saucers_alive() + pending_saucers_;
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
  if (!weapons_ok_) {
    message_ = "WEAPONS DAMAGED";
    return;
  }
  if (!engines_ok_) {
    message_ = "ENGINES DAMAGED";
    return;
  }
  if (!scanner_ok_) {
    message_ = "SCANNER DAMAGED";
    return;
  }
  if (campaign_ && fight_cleared()) {
    message_ = "GROUP CLEAR";
    return;
  }
  if (!campaign_ && pack_cleared_) {
    message_ = "RAIDERS CLEAR";
    return;
  }
  if (command_.alive) {
    message_ = "COMMAND SHIP";
    return;
  }
  if (saucers_alive() > 0 && raiders_alive() == 0) {
    message_ = "SAUCERS";
    return;
  }
  if (over_world_)
    message_ = "ORBIT " + place_;
  else
    message_ = "OPEN SPACE";
}

void Battle::spawn_opening_pack()
{
  spawn_raiders(kOpeningRaiders);
}

void Battle::spawn_raiders(int count)
{
  raiders_.clear();
  pack_cleared_ = false;
  for (int i = 0; i < count; ++i) {
    Raider raider;
    raider.x = (next_unit() * 2.0 - 1.0) * 1.6;
    raider.y = (next_unit() * 2.0 - 1.0) * 0.26;
    raider.z = 3.2 + next_unit() * 3.4;
    raider.vx = (next_unit() * 2.0 - 1.0) * 0.35;
    raider.vy = (next_unit() * 2.0 - 1.0) * 0.10;
    raider.alive = true;
    raiders_.push_back(raider);
  }
}

void Battle::spawn_saucers(int count)
{
  saucers_.clear();
  for (int i = 0; i < count; ++i) {
    Saucer saucer;
    saucer.x = (next_unit() * 2.0 - 1.0) * 1.4;
    saucer.y = (next_unit() * 2.0 - 1.0) * 0.28;
    saucer.z = 3.6 + next_unit() * 2.8;
    saucer.vx = (next_unit() * 2.0 - 1.0) * 0.22;
    saucer.vy = (next_unit() * 2.0 - 1.0) * 0.14;
    saucer.alive = true;
    saucer.shields_up = true;
    saucer.hull = kSaucerHull;
    saucer.fire_wait = 1.2 + next_unit();
    saucers_.push_back(saucer);
  }
}

void Battle::spawn_command()
{
  command_.x = (next_unit() * 2.0 - 1.0) * 0.6;
  command_.y = (next_unit() * 2.0 - 1.0) * 0.18;
  command_.z = 5.4;
  command_.vx = 0.12;
  command_.alive = true;
  command_.age = 0;
  command_.hull = pending_command_hull_ > 0 ? pending_command_hull_ : kCommandHull;
  command_seen_ = true;
}

void Battle::set_command_hull(int hull)
{
  pending_command_hull_ = std::max(0, hull);
  if (command_.alive)
    command_.hull = pending_command_hull_;
}

void Battle::try_fire()
{
  if (paused_ || view_ != View::Cockpit || bomb_sight_ || shot_wait_ > 0.0 || !weapons_ok_)
    return;

  Pulse pulse;
  pulse.x = 0;
  pulse.y = 0;
  pulse.z = Starfield::kNear + 0.08;
  pulse.live = true;
  pulse.misfire = overheated_;
  pulse.ion = ion_;
  pulses_.push_back(pulse);
  if (pulse.misfire)
    ++misfire_cues_;
  else if (pulse.ion)
    ++ion_cues_;
  else
    ++pulse_cues_;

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

  tick_enemies(dt, yaw_rate, climb_rate);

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
    hit_pulse(pulse);
  }

  pulses_.erase(std::remove_if(pulses_.begin(), pulses_.end(),
                               [](const Pulse& pulse) { return !pulse.live; }),
                pulses_.end());

  tick_bolts(dt, yaw_rate, climb_rate);
  advance_phase();

  if (!campaign_) {
    if (!pack_cleared_ && raiders_alive() == 0 && !raiders_.empty())
      pack_cleared_ = true;
    if (raiders_.empty())
      pack_cleared_ = true;
  } else {
    pack_cleared_ = fight_cleared();
    ion_ = raiders_alive() == 0 && (saucers_alive() > 0 || command_.alive);
  }

  refresh_message();
}

void Battle::tick_enemies(double dt, double yaw_rate, double climb_rate)
{
  for (Raider& raider : raiders_) {
    if (!raider.alive)
      continue;
    carry(raider.x, raider.y, raider.z, dt, yaw_rate, climb_rate);
    raider.x += raider.vx * dt;
    raider.y += raider.vy * dt;
    raider.z -= 0.55 * dt;
    if (raider.x > 2.4 || raider.x < -2.4)
      raider.vx = -raider.vx;
    if (raider.y > 0.42 || raider.y < -0.42)
      raider.vy = -raider.vy;
    if (raider.z < Starfield::kNear + 0.12)
      raider.z = Starfield::kFar - 0.4;
  }

  for (Saucer& saucer : saucers_) {
    if (!saucer.alive)
      continue;
    carry(saucer.x, saucer.y, saucer.z, dt, yaw_rate, climb_rate);
    saucer.x += saucer.vx * dt;
    saucer.y += saucer.vy * dt;
    saucer.z -= 0.28 * dt;
    if (saucer.x > 2.2 || saucer.x < -2.2)
      saucer.vx = -saucer.vx;
    if (saucer.y > 0.40 || saucer.y < -0.40)
      saucer.vy = -saucer.vy;
    if (saucer.z < Starfield::kNear + 0.18)
      saucer.z = Starfield::kFar - 0.5;
    saucer.fire_wait -= dt;
    if (saucer.fire_wait <= 0.0) {
      saucer.shields_up = false;
      saucer.fire_wait = 1.6;
      if (campaign_) {
        Bolt bolt;
        bolt.x = saucer.x;
        bolt.y = saucer.y;
        bolt.z = saucer.z;
        bolt.age = 0;
        bolt.live = true;
        bolts_.push_back(bolt);
      }
    } else if (saucer.fire_wait < 1.15) {
      saucer.shields_up = true;
    }
  }

  if (command_.alive) {
    carry(command_.x, command_.y, command_.z, dt, yaw_rate, climb_rate);
    command_.x += command_.vx * dt;
    command_.z -= 0.16 * dt;
    command_.age += dt;
    if (command_.x > 1.6 || command_.x < -1.6)
      command_.vx = -command_.vx;
    if (command_.z < Starfield::kNear + 0.4)
      command_.z = Starfield::kFar - 0.6;
  }

  if (!campaign_)
    return;

  enemy_wait_ -= dt;
  if (enemy_wait_ > 0.0)
    return;
  enemy_wait_ = 1.15;
  for (const Raider& raider : raiders_) {
    if (!raider.alive)
      continue;
    if (next_unit() > 0.45)
      continue;
    Bolt bolt;
    bolt.x = raider.x;
    bolt.y = raider.y;
    bolt.z = raider.z;
    bolt.age = 0;
    bolt.live = true;
    bolts_.push_back(bolt);
    break;
  }
  if (command_.alive) {
    Bolt bolt;
    bolt.x = command_.x;
    bolt.y = command_.y;
    bolt.z = command_.z;
    bolt.age = 0;
    bolt.live = true;
    bolts_.push_back(bolt);
  }
}

void Battle::tick_bolts(double dt, double yaw_rate, double climb_rate)
{
  for (Bolt& bolt : bolts_) {
    if (!bolt.live)
      continue;
    carry(bolt.x, bolt.y, bolt.z, dt, yaw_rate, climb_rate);
    bolt.age += dt;
    bolt.z -= 2.4 * dt;
    bolt.x *= 1.0 - 0.35 * dt;
    bolt.y *= 1.0 - 0.35 * dt;
    if (bolt.z < Starfield::kNear + 0.10) {
      bolt.live = false;
      if (std::hypot(bolt.x, bolt.y) < 0.55)
        ++cutter_hits_;
    }
  }
  bolts_.erase(
      std::remove_if(bolts_.begin(), bolts_.end(), [](const Bolt& bolt) { return !bolt.live; }),
      bolts_.end());
}

void Battle::advance_phase()
{
  if (!campaign_ || !engaged_)
    return;
  if (raiders_alive() > 0)
    return;
  if (pending_saucers_ > 0) {
    spawn_saucers(pending_saucers_);
    pending_saucers_ = 0;
    return;
  }
  if (saucers_alive() > 0)
    return;
  if (wants_command_ && !command_seen_)
    spawn_command();
}

bool Battle::hit_pulse(Pulse& pulse)
{
  const double radius = (pulse.ion ? kHitRadius + 0.08 : kHitRadius) * (scanner_ok_ ? 1.0 : 0.55);
  for (Raider& raider : raiders_) {
    if (!raider.alive)
      continue;
    const double dx = pulse.x - raider.x;
    const double dy = pulse.y - raider.y;
    const double dz = pulse.z - raider.z;
    if (dx * dx + dy * dy + dz * dz <= radius * radius) {
      raider.alive = false;
      pulse.live = false;
      ++hits_;
      ++raider_kills_;
      ++destroy_cues_;
      return true;
    }
  }
  for (Saucer& saucer : saucers_) {
    if (!saucer.alive)
      continue;
    const double dx = pulse.x - saucer.x;
    const double dy = pulse.y - saucer.y;
    const double dz = pulse.z - saucer.z;
    if (dx * dx + dy * dy + dz * dz <= (radius + 0.06) * (radius + 0.06)) {
      if (campaign_ && saucer.shields_up && !pulse.ion)
        continue;
      pulse.live = false;
      ++hits_;
      --saucer.hull;
      if (saucer.hull <= 0) {
        saucer.alive = false;
        ++saucer_kills_;
        ++destroy_cues_;
      }
      return true;
    }
  }
  if (command_.alive) {
    const double dx = pulse.x - command_.x;
    const double dy = pulse.y - command_.y;
    const double dz = pulse.z - command_.z;
    if (dx * dx + dy * dy + dz * dz <= (radius + 0.18) * (radius + 0.18)) {
      pulse.live = false;
      ++hits_;
      --command_.hull;
      if (command_.hull <= 0) {
        command_.alive = false;
        ++command_kills_;
        ++destroy_cues_;
      }
      return true;
    }
  }
  return false;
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
