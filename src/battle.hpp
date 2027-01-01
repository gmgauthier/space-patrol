/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "starfield.hpp"

#include <cstdint>
#include <string>

namespace space_patrol {

enum class View { Cockpit, Chart };

/* Headless cockpit. Holds pose, speed, climb, pause, and the starfield. */
class Battle {
 public:
  static constexpr double kCruise = 1.15;
  static constexpr double kMinSpeed = 0.25;
  static constexpr double kMaxSpeed = 3.2;
  static constexpr double kYawRate = 1.35;
  static constexpr double kClimbRate = 1.15;
  static constexpr double kSpeedStep = 1.6;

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
  void note_fire();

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
  const std::string& message() const
  {
    return message_;
  }
  const Starfield& starfield() const
  {
    return stars_;
  }

 private:
  void refresh_message();

  Starfield stars_;
  View view_ = View::Cockpit;
  bool paused_ = false;
  bool over_world_ = true;
  bool shields_ = true;
  bool scanner_systems_ = false;
  bool bomb_sight_ = false;
  int yaw_input_ = 0;
  int speed_input_ = 0;
  int climb_input_ = 0;
  double speed_ = kCruise;
  double climb_ = 0;
  std::string place_ = "VALE";
  std::string message_ = "ORBIT VALE";
};

}  // namespace space_patrol
