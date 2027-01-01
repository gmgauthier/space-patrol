/* SPDX-License-Identifier: Unlicense */

#include "world.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace space_patrol {
namespace {

constexpr double kPi = 3.14159265358979323846;

double dist(Vec2 a, Vec2 b)
{
  const double dx = a.x - b.x;
  const double dy = a.y - b.y;
  return std::sqrt(dx * dx + dy * dy);
}

}  // namespace

void World::reset()
{
  bodies_ = {
      {BodyKind::Star, "HELIOS", 0.0, 0.0, 0.0, -1, 0, true},
      {BodyKind::World, "NIVAL", 1.15, 0.40, 0.22, -1, 4, true},
      {BodyKind::World, "DUNE", 1.85, 2.10, 0.16, -1, 5, true},
      {BodyKind::World, "VALE", 2.55, 4.00, 0.12, -1, 6, true},
      {BodyKind::Moon, "PELLA", 0.38, 1.20, 0.55, kVale, 3, true},
      {BodyKind::Station, "STATION A", kStationOrbit, 0.20, 0.0, -1, 0, true},
      {BodyKind::Station, "STATION B", kStationOrbit, 0.20 + 2.0 * kPi / 3.0, 0.0, -1, 0, true},
      {BodyKind::Station, "STATION C", kStationOrbit, 0.20 + 4.0 * kPi / 3.0, 0.0, -1, 0, true},
  };
  location_ = kVale;
  cursor_ = body_pos(location_);
  stick_x_ = 0;
  stick_y_ = 0;
  circled_ = -1;
  warp_dest_ = -1;
  paused_ = false;
  warping_ = false;
  arrived_ = false;
  warp_left_ = 0;
  energy_ = kMaxEnergy;
  refresh_circled();
}

void World::tick(double dt)
{
  if (paused_ || dt <= 0.0)
    return;

  for (Body& body : bodies_) {
    if (body.omega != 0.0)
      body.angle += body.omega * dt;
  }

  if (warping_) {
    warp_left_ -= dt;
    if (warp_left_ <= 0.0) {
      warping_ = false;
      warp_left_ = 0;
      location_ = warp_dest_;
      warp_dest_ = -1;
      cursor_ = body_pos(location_);
      arrived_ = true;
      refresh_circled();
    }
    return;
  }

  if (stick_x_ != 0 || stick_y_ != 0) {
    cursor_.x += stick_x_ * kCursorSpeed * dt;
    cursor_.y += stick_y_ * kCursorSpeed * dt;
    clamp_cursor();
  } else if (circled_ == location_) {
    cursor_ = body_pos(location_);
  }
  refresh_circled();
}

void World::set_paused(bool paused)
{
  paused_ = paused;
}

void World::set_stick(int x, int y)
{
  stick_x_ = x < 0 ? -1 : (x > 0 ? 1 : 0);
  stick_y_ = y < 0 ? -1 : (y > 0 ? 1 : 0);
}

void World::set_cursor(double x, double y)
{
  cursor_.x = x;
  cursor_.y = y;
  clamp_cursor();
  refresh_circled();
}

bool World::request_warp()
{
  if (paused_ || warping_ || !warp_target(circled_))
    return false;
  warping_ = true;
  warp_dest_ = circled_;
  warp_left_ = kWarpTime;
  arrived_ = false;
  energy_ = std::max(0.0, energy_ - kWarpCost);
  stick_x_ = 0;
  stick_y_ = 0;
  return true;
}

bool World::consume_arrival()
{
  if (!arrived_)
    return false;
  arrived_ = false;
  return true;
}

bool World::over_world() const
{
  if (location_ < 0 || location_ >= static_cast<int>(bodies_.size()))
    return true;
  const BodyKind kind = bodies_[static_cast<std::size_t>(location_)].kind;
  return kind == BodyKind::World || kind == BodyKind::Moon;
}

Vec2 World::cutter() const
{
  return body_pos(location_);
}

Vec2 World::body_pos(int index) const
{
  const Body& body = bodies_.at(static_cast<std::size_t>(index));
  if (body.kind == BodyKind::Star)
    return {};
  if (body.parent >= 0) {
    const Vec2 parent = body_pos(body.parent);
    return {parent.x + body.orbit_r * std::cos(body.angle),
            parent.y + body.orbit_r * std::sin(body.angle)};
  }
  return {body.orbit_r * std::cos(body.angle), body.orbit_r * std::sin(body.angle)};
}

std::string World::place_name() const
{
  return body(location_).name;
}

std::string World::chart_readout() const
{
  if (!warp_target(circled_))
    return "NO TARGET";
  const Body& target = body(circled_);
  std::ostringstream out;
  out << target.name;
  if (target.kind == BodyKind::World || target.kind == BodyKind::Moon)
    out << "  CITIES " << target.cities << "  RAIDERS 0  SAUCERS 0";
  else if (target.kind == BodyKind::Station)
    out << (target.alive ? "  HARBOUR" : "  GONE");
  return out.str();
}

std::string World::chart_message() const
{
  if (warping_)
    return "WARP";
  if (warp_target(circled_))
    return body(circled_).name;
  return "SYSTEM CHART";
}

void World::refresh_circled()
{
  circled_ = -1;
  double best = kCapture;
  for (int i = 0; i < static_cast<int>(bodies_.size()); ++i) {
    if (!warp_target(i))
      continue;
    const double d = dist(cursor_, body_pos(i));
    if (d <= best) {
      best = d;
      circled_ = i;
    }
  }
}

void World::clamp_cursor()
{
  const double limit = kStationOrbit + 0.55;
  const double r = std::sqrt(cursor_.x * cursor_.x + cursor_.y * cursor_.y);
  if (r > limit && r > 0.0) {
    cursor_.x *= limit / r;
    cursor_.y *= limit / r;
  }
}

bool World::warp_target(int index) const
{
  if (index < 0 || index >= static_cast<int>(bodies_.size()))
    return false;
  const Body& target = bodies_[static_cast<std::size_t>(index)];
  if (!target.alive)
    return false;
  return target.kind == BodyKind::World || target.kind == BodyKind::Moon ||
         target.kind == BodyKind::Station;
}

}  // namespace space_patrol
