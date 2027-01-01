/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>
#include <vector>

namespace space_patrol {

enum class BodyKind { Star, World, Moon, Station };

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

/* Headless chart. Helios, four worlds, three stations, trajectory, and warp. */
class World {
 public:
  static constexpr double kMaxEnergy = 100.0;
  static constexpr double kWarpCost = 6.0;
  static constexpr double kWarpTime = 1.10;
  static constexpr double kCursorSpeed = 2.20;
  static constexpr double kCapture = 0.48;
  static constexpr double kStationOrbit = 3.45;
  static constexpr int kVale = 3;
  static constexpr int kFirstStation = 5;

  void reset();
  void tick(double dt);
  void set_paused(bool paused);
  void set_stick(int x, int y);
  void set_cursor(double x, double y);

  bool request_warp();
  bool consume_arrival();

  bool paused() const
  {
    return paused_;
  }
  bool warping() const
  {
    return warping_;
  }
  bool over_world() const;
  int location() const
  {
    return location_;
  }
  int circled() const
  {
    return circled_;
  }
  double energy() const
  {
    return energy_;
  }
  Vec2 cutter() const;
  Vec2 cursor() const
  {
    return cursor_;
  }
  Vec2 body_pos(int index) const;
  const std::vector<Body>& bodies() const
  {
    return bodies_;
  }
  const Body& body(int index) const
  {
    return bodies_.at(static_cast<std::size_t>(index));
  }

  std::string place_name() const;
  std::string chart_readout() const;
  std::string chart_message() const;

 private:
  void refresh_circled();
  void clamp_cursor();
  bool warp_target(int index) const;

  std::vector<Body> bodies_;
  Vec2 cursor_;
  int stick_x_ = 0;
  int stick_y_ = 0;
  int location_ = kVale;
  int circled_ = -1;
  int warp_dest_ = -1;
  bool paused_ = false;
  bool warping_ = false;
  bool arrived_ = false;
  double warp_left_ = 0;
  double energy_ = kMaxEnergy;
};

}  // namespace space_patrol
