/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <cstdint>
#include <vector>

namespace space_patrol {

/* Camera looks along +z. +x is right, +y is up.
 * Screen x grows right. Screen y grows down.
 * Right yaw slides stars left. Climb slides stars down.
 * Forward flight pulls stars toward the camera and recycles them at the near plane. */
struct Star {
  double x = 0;
  double y = 0;
  double z = 1;
};

struct ScreenStar {
  double x = 0;
  double y = 0;
  double size = 1;
};

class Starfield {
 public:
  static constexpr int kCount = 160;
  static constexpr double kNear = 0.35;
  static constexpr double kFar = 8.0;
  static constexpr double kFocal = 220.0;

  void reset(std::uint32_t seed);
  void tick(double dt, double speed, double yaw_rate, double climb_rate);

  const std::vector<Star>& stars() const
  {
    return stars_;
  }

  ScreenStar project(const Star& star, double width, double height) const;
  double mean_z() const;
  double mean_screen_x(double width, double height) const;
  double mean_screen_y(double width, double height) const;

 private:
  void spawn(Star& star, bool far_plane);

  std::vector<Star> stars_;
  std::uint32_t seed_ = 1;
};

}  // namespace space_patrol
