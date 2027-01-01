/* SPDX-License-Identifier: Unlicense */

#include "starfield.hpp"

#include <algorithm>
#include <cmath>

namespace space_patrol {
namespace {

std::uint32_t next_u32(std::uint32_t& state)
{
  state = state * 1664525u + 1013904223u;
  return state;
}

double next_unit(std::uint32_t& state)
{
  return (next_u32(state) >> 8) * (1.0 / 16777216.0);
}

}  // namespace

void Starfield::reset(std::uint32_t seed)
{
  seed_ = seed == 0 ? 1u : seed;
  stars_.assign(kCount, Star{});
  for (Star& star : stars_)
    spawn(star, false);
}

void Starfield::spawn(Star& star, bool far_plane)
{
  star.x = (next_unit(seed_) * 2.0 - 1.0) * 3.4;
  star.y = (next_unit(seed_) * 2.0 - 1.0) * 2.4;
  if (far_plane)
    star.z = kFar;
  else
    star.z = kNear + next_unit(seed_) * (kFar - kNear);
}

void Starfield::tick(double dt, double speed, double yaw_rate, double climb_rate)
{
  if (dt <= 0.0)
    return;
  const double yaw = yaw_rate * dt;
  const double climb = climb_rate * dt;
  const double rush = speed * dt;
  for (Star& star : stars_) {
    star.x -= yaw * star.z;
    star.y -= climb;
    star.z -= rush;
    if (star.z < kNear || star.z > kFar + 0.5)
      spawn(star, true);
  }
}

ScreenStar Starfield::project(const Star& star, double width, double height) const
{
  ScreenStar out;
  const double z = std::max(star.z, kNear);
  out.x = width * 0.5 + (star.x / z) * kFocal;
  out.y = height * 0.5 - (star.y / z) * kFocal;
  out.size = std::clamp(2.4 / z, 0.7, 2.6);
  return out;
}

double Starfield::mean_z() const
{
  if (stars_.empty())
    return 0;
  double sum = 0;
  for (const Star& star : stars_)
    sum += star.z;
  return sum / static_cast<double>(stars_.size());
}

double Starfield::mean_screen_x(double width, double height) const
{
  if (stars_.empty())
    return 0;
  double sum = 0;
  for (const Star& star : stars_)
    sum += project(star, width, height).x;
  return sum / static_cast<double>(stars_.size());
}

double Starfield::mean_screen_y(double width, double height) const
{
  if (stars_.empty())
    return 0;
  double sum = 0;
  for (const Star& star : stars_)
    sum += project(star, width, height).y;
  return sum / static_cast<double>(stars_.size());
}

}  // namespace space_patrol
