/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace space_patrol {

enum class BodyKind { Star, World, Moon, Station };

enum class Lose { None, Energy, Ship, Cities, Stations };

struct Vec2 {
  double x = 0;
  double y = 0;
};

struct Body {
  BodyKind kind = BodyKind::World;
  const char* name = "";
  double orbit_r = 0;
  double angle = 0;
  double omega = 0;
  int parent = -1;
  int cities = 0;
  bool alive = true;
};

struct Group {
  int id = 0;
  Vec2 pos;
  int target = -1;
  int raiders = 0;
  int saucers = 0;
  bool command = false;
  int command_hull = 3;
  bool attacking = false;
  bool alive = true;
  double speed = 0.60;
  double city_wait = 0;
  double station_wait = 0;
};

/* Headless chart. Helios, four worlds, three stations, groups, energy, and lose. */
class World {
 public:
  static constexpr double kMaxEnergy = 100.0;
  static constexpr double kMaxHull = 100.0;
  static constexpr double kWarpCost = 6.0;
  static constexpr double kWarpTime = 1.10;
  static constexpr double kDockTime = 1.40;
  static constexpr double kCursorSpeed = 1.35;
  static constexpr double kCapture = 0.48;
  static constexpr double kStationOrbit = 3.45;
  static constexpr double kRim = 4.00;
  static constexpr double kEnergyLow = 20.0;
  static constexpr double kHullLow = 20.0;
  static constexpr double kIdleDrain = 0.06;
  static constexpr double kShieldDrain = 0.42;
  static constexpr double kHitShield = 3.5;
  static constexpr double kHitHull = 14.0;
  static constexpr double kCityPeriod = 6.0;
  static constexpr double kStationPeriod = 9.0;
  static constexpr double kGroupSpeed = 0.60;
  static constexpr int kVale = 3;
  static constexpr int kFirstStation = 5;
  static constexpr int kChartCap = 4;
  static constexpr int kDestroyerGate = 3;

  void reset();
  void tick(double dt);
  void set_paused(bool paused);
  void set_stick(int x, int y);
  void set_cursor(double x, double y);
  void set_shields(bool on);
  void set_energy(double energy);
  void set_hull(double hull);
  void set_engines(bool ok);
  void set_weapons(bool ok);
  void set_scanner(bool ok);
  void set_radio(bool ok);

  bool request_warp();
  bool consume_arrival();
  void note_hit();
  void note_raiders(int left);
  void note_saucers(int left);
  void note_command(bool alive);
  void note_command_hull(int hull);
  void note_group(int id, int raiders, int saucers, bool command, int command_hull);
  bool consume_group_cleared();

  int add_group(int target, int raiders, int saucers, bool command, Vec2 pos);
  void place_group(int index, Vec2 pos);
  void set_group_attacking(int index, bool attacking);

  bool paused() const
  {
    return paused_;
  }
  bool warping() const
  {
    return warping_;
  }
  double warp_left() const
  {
    return warp_left_;
  }
  bool docking() const
  {
    return docking_;
  }
  bool over_world() const;
  bool shields() const
  {
    return shields_;
  }
  bool radio() const
  {
    return radio_;
  }
  bool engines_ok() const
  {
    return engines_ok_;
  }
  bool weapons_ok() const
  {
    return weapons_ok_;
  }
  bool scanner_ok() const
  {
    return scanner_ok_;
  }
  Lose lost() const
  {
    return lost_;
  }
  int location() const
  {
    return location_;
  }
  int location_group() const
  {
    return location_group_;
  }
  int circled() const
  {
    return circled_;
  }
  int circled_group() const
  {
    return circled_group_;
  }
  int groups_cleared() const
  {
    return groups_cleared_;
  }
  int score() const
  {
    return score_;
  }
  double energy() const
  {
    return energy_;
  }
  double hull() const
  {
    return hull_;
  }
  Vec2 cutter() const;
  Vec2 cursor() const
  {
    return cursor_;
  }
  Vec2 body_pos(int index) const;
  Vec2 group_pos(int index) const;
  const std::vector<Body>& bodies() const
  {
    return bodies_;
  }
  const std::vector<Group>& groups() const
  {
    return groups_;
  }
  const Body& body(int index) const
  {
    return bodies_.at(static_cast<std::size_t>(index));
  }
  const Group* group_here() const;
  const Group* group_at(int index) const;
  const Group* group_by_id(int id) const;

  int cities_left() const;
  int stations_left() const;
  int raiders_at(int body) const;
  int saucers_at(int body) const;
  bool saucers_open() const;

  std::string place_name() const;
  std::string chart_readout() const;
  std::string chart_message() const;
  std::string lose_message() const;
  std::string rank() const;

  void add_score(int points);
  void finish_score();

 private:
  void refresh_circled();
  void clamp_cursor();
  bool warp_body(int index) const;
  bool chart_body(int index) const;
  bool warp_group(int index) const;
  void tick_groups(double dt);
  void tick_dock(double dt);
  void drain(double dt);
  void check_lose();
  void arrive_at(int body, int group);
  void start_dock();
  void sync_attack_pos(Group& group);
  void spawn_next_group();
  void retarget_empty_worlds();
  void retarget_group(Group& group);
  Group* fighting_group();
  void clear_group(Group& group);
  void damage_system();
  void repair_systems();
  int live_groups() const;
  int wanted_groups() const;
  int pick_target();
  Vec2 rim_point(int salt) const;

  std::vector<Body> bodies_;
  std::vector<Group> groups_;
  Vec2 cursor_;
  int stick_x_ = 0;
  int stick_y_ = 0;
  int location_ = kVale;
  int location_group_ = -1;
  int circled_ = -1;
  int circled_group_ = -1;
  int warp_dest_ = -1;
  int warp_group_ = -1;
  int next_group_id_ = 1;
  int groups_cleared_ = 0;
  int score_ = 0;
  int spawn_salt_ = 1;
  bool paused_ = false;
  bool warping_ = false;
  bool arrived_ = false;
  bool docking_ = false;
  bool shields_ = true;
  bool engines_ok_ = true;
  bool weapons_ok_ = true;
  bool scanner_ok_ = true;
  bool radio_ = true;
  int damage_salt_ = 1;
  bool group_cleared_ = false;
  bool scored_end_ = false;
  double warp_left_ = 0;
  double dock_left_ = 0;
  double energy_ = kMaxEnergy;
  double hull_ = kMaxHull;
  Lose lost_ = Lose::None;
};

}  // namespace space_patrol
