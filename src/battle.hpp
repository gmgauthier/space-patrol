/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "starfield.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace space_patrol {

enum class View { Cockpit, Chart };

/* Camera looks along +z. +x is right, +y is up. Same frame as Starfield. */
struct Raider {
  double x = 0;
  double y = 0;
  double z = 1;
  double vx = 0;
  double vy = 0;
  bool alive = true;
};

struct Saucer {
  double x = 0;
  double y = 0;
  double z = 1;
  double vx = 0;
  double vy = 0;
  bool alive = true;
  bool shields_up = true;
  int hull = 2;
  double fire_wait = 0;
};

struct CommandShip {
  double x = 0;
  double y = 0;
  double z = 1;
  double vx = 0;
  double age = 0;
  bool alive = false;
  int hull = 0;
};

struct Pulse {
  double x = 0;
  double y = 0;
  double z = 1;
  bool live = true;
  bool misfire = false;
  bool ion = false;
};

struct Bolt {
  double x = 0;
  double y = 0;
  double z = 1;
  double age = 0;
  bool live = true;
};

/* Headless cockpit. Pose, speed, climb, pause, starfield, and the fight. */
class Battle {
 public:
  static constexpr double kCruise = 1.15;
  static constexpr double kMinSpeed = 0.25;
  static constexpr double kMaxSpeed = 3.2;
  static constexpr double kYawRate = 0.88;
  static constexpr double kClimbRate = 1.15;
  static constexpr double kSpeedStep = 1.6;
  static constexpr int kOpeningRaiders = 5;
  static constexpr double kShotSpeed = 7.4;
  static constexpr double kShotGap = 0.16;
  static constexpr double kHitRadius = 0.28;
  static constexpr double kHeatShot = 0.20;
  static constexpr double kHeatCool = 0.38;
  static constexpr double kOverheat = 1.0;
  static constexpr double kCoolReady = 0.55;
  static constexpr int kSaucerHull = 2;
  static constexpr int kCommandHull = 3;

  void reset(std::uint32_t seed = 1);
  void tick(double dt);

  void set_yaw_input(int dir);
  void set_speed_input(int dir);
  void set_climb_input(int dir);
  void set_paused(bool paused);
  void toggle_pause();
  void set_view(View view);
  void toggle_view();
  void set_over_world(bool over_world);
  void set_place_name(const std::string& name);
  void set_shields(bool on);
  void toggle_shields();
  void cycle_scanner();
  void cycle_weapon();
  void set_fire_held(bool held);
  void note_fire();
  void set_engines_ok(bool ok);
  void set_weapons_ok(bool ok);
  void set_scanner_ok(bool ok);

  void clear_raiders();
  void add_raider(double x, double y, double z);
  void begin_fight(int raiders, int saucers, bool command, int command_hull = kCommandHull);
  void clear_fight();
  int take_cutter_hits();
  int take_raider_kills();
  int take_saucer_kills();
  int take_command_kills();
  int take_pulse_cues();
  int take_ion_cues();
  int take_misfire_cues();
  int take_destroy_cues();

  bool paused() const
  {
    return paused_;
  }
  bool over_world() const
  {
    return over_world_;
  }
  bool shields() const
  {
    return shields_;
  }
  bool scanner_systems() const
  {
    return scanner_systems_;
  }
  bool bomb_sight() const
  {
    return bomb_sight_;
  }
  bool fire_held() const
  {
    return fire_held_;
  }
  bool overheated() const
  {
    return overheated_;
  }
  bool pack_cleared() const
  {
    return pack_cleared_;
  }
  bool campaign() const
  {
    return campaign_;
  }
  bool engaged() const
  {
    return engaged_;
  }
  bool ion_cannon() const
  {
    return ion_;
  }
  bool fight_cleared() const;
  View view() const
  {
    return view_;
  }
  double speed() const
  {
    return speed_;
  }
  double climb() const
  {
    return climb_;
  }
  double heat() const
  {
    return heat_;
  }
  int raiders_alive() const;
  int saucers_alive() const;
  int saucers_left() const;
  bool command_alive() const
  {
    return command_.alive;
  }
  int command_hull() const
  {
    return command_.alive ? command_.hull : 0;
  }
  int hits() const
  {
    return hits_;
  }
  int misses() const
  {
    return misses_;
  }
  const std::string& message() const
  {
    return message_;
  }
  const Starfield& starfield() const
  {
    return stars_;
  }
  const std::vector<Raider>& raiders() const
  {
    return raiders_;
  }
  const std::vector<Saucer>& saucers() const
  {
    return saucers_;
  }
  const CommandShip& command() const
  {
    return command_;
  }
  const std::vector<Pulse>& pulses() const
  {
    return pulses_;
  }
  const std::vector<Bolt>& bolts() const
  {
    return bolts_;
  }

 private:
  void refresh_message();
  void spawn_opening_pack();
  void spawn_raiders(int count);
  void spawn_saucers(int count);
  void spawn_command();
  void set_command_hull(int hull);
  void try_fire();
  void tick_fight(double dt, double yaw_rate, double climb_rate);
  void tick_enemies(double dt, double yaw_rate, double climb_rate);
  void tick_bolts(double dt, double yaw_rate, double climb_rate);
  void advance_phase();
  void carry(double& x, double& y, double& z, double dt, double yaw_rate, double climb_rate) const;
  bool hit_pulse(Pulse& pulse);
  std::uint32_t next_u32();
  double next_unit();

  Starfield stars_;
  std::vector<Raider> raiders_;
  std::vector<Saucer> saucers_;
  std::vector<Pulse> pulses_;
  std::vector<Bolt> bolts_;
  CommandShip command_;
  View view_ = View::Cockpit;
  bool paused_ = false;
  bool over_world_ = true;
  bool shields_ = true;
  bool scanner_systems_ = false;
  bool bomb_sight_ = false;
  bool fire_held_ = false;
  bool overheated_ = false;
  bool pack_cleared_ = false;
  bool campaign_ = false;
  bool engaged_ = false;
  bool wants_command_ = false;
  bool command_seen_ = false;
  bool ion_ = false;
  int pending_saucers_ = 0;
  int pending_command_hull_ = kCommandHull;
  bool engines_ok_ = true;
  bool weapons_ok_ = true;
  bool scanner_ok_ = true;
  int yaw_input_ = 0;
  int speed_input_ = 0;
  int climb_input_ = 0;
  int hits_ = 0;
  int misses_ = 0;
  int cutter_hits_ = 0;
  int raider_kills_ = 0;
  int saucer_kills_ = 0;
  int command_kills_ = 0;
  int pulse_cues_ = 0;
  int ion_cues_ = 0;
  int misfire_cues_ = 0;
  int destroy_cues_ = 0;
  double speed_ = kCruise;
  double climb_ = 0;
  double heat_ = 0;
  double shot_wait_ = 0;
  double enemy_wait_ = 0;
  std::uint32_t seed_ = 1;
  std::string place_ = "VALE";
  std::string message_ = "ORBIT VALE";
};

}  // namespace space_patrol
