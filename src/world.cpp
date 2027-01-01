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

Vec2 step_toward(Vec2 from, Vec2 to, double step)
{
  const double d = dist(from, to);
  if (d <= step || d <= 0.0)
    return to;
  const double t = step / d;
  return {from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t};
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
  groups_.clear();
  location_ = kVale;
  location_group_ = -1;
  cursor_ = body_pos(location_);
  stick_x_ = 0;
  stick_y_ = 0;
  circled_ = -1;
  circled_group_ = -1;
  warp_dest_ = -1;
  warp_group_ = -1;
  next_group_id_ = 1;
  groups_cleared_ = 0;
  score_ = 0;
  spawn_salt_ = 1;
  paused_ = false;
  warping_ = false;
  arrived_ = false;
  docking_ = false;
  shields_ = true;
  engines_ok_ = true;
  weapons_ok_ = true;
  scanner_ok_ = true;
  radio_ = true;
  damage_salt_ = 1;
  group_cleared_ = false;
  scored_end_ = false;
  warp_left_ = 0;
  dock_left_ = 0;
  energy_ = kMaxEnergy;
  hull_ = kMaxHull;
  lost_ = Lose::None;

  Group opening;
  opening.id = next_group_id_++;
  opening.target = kVale;
  opening.raiders = 5;
  opening.saucers = 0;
  opening.command = true;
  opening.command_hull = 3;
  opening.attacking = true;
  opening.alive = true;
  opening.speed = kGroupSpeed;
  sync_attack_pos(opening);
  groups_.push_back(opening);

  Group inbound;
  inbound.id = next_group_id_++;
  inbound.target = 2;
  inbound.raiders = 3;
  inbound.saucers = 0;
  inbound.command = true;
  inbound.command_hull = 3;
  inbound.attacking = false;
  inbound.alive = true;
  inbound.speed = kGroupSpeed;
  inbound.pos = rim_point(2);
  groups_.push_back(inbound);

  refresh_circled();
}

void World::tick(double dt)
{
  if (paused_ || dt <= 0.0 || lost_ != Lose::None)
    return;

  for (Body& body : bodies_) {
    if (body.omega != 0.0)
      body.angle += body.omega * dt;
  }

  tick_groups(dt);
  retarget_empty_worlds();

  if (warping_) {
    warp_left_ -= dt;
    if (warp_left_ <= 0.0) {
      warping_ = false;
      warp_left_ = 0;
      arrive_at(warp_dest_, warp_group_);
      warp_dest_ = -1;
      warp_group_ = -1;
      arrived_ = true;
      refresh_circled();
    }
    check_lose();
    return;
  }

  if (docking_)
    tick_dock(dt);
  else
    drain(dt);

  if (stick_x_ != 0 || stick_y_ != 0) {
    cursor_.x += stick_x_ * kCursorSpeed * dt;
    cursor_.y += stick_y_ * kCursorSpeed * dt;
    clamp_cursor();
  } else if (circled_ == location_ && location_group_ < 0) {
    cursor_ = body_pos(location_);
  } else if (circled_group_ == location_group_ && location_group_ >= 0) {
    cursor_ = group_pos(location_group_);
  }
  refresh_circled();
  check_lose();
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

void World::set_shields(bool on)
{
  shields_ = on;
}

void World::set_energy(double energy)
{
  energy_ = std::clamp(energy, 0.0, kMaxEnergy);
  check_lose();
}

void World::set_hull(double hull)
{
  hull_ = std::clamp(hull, 0.0, kMaxHull);
  check_lose();
}

void World::set_engines(bool ok)
{
  engines_ok_ = ok;
}

void World::set_weapons(bool ok)
{
  weapons_ok_ = ok;
}

void World::set_scanner(bool ok)
{
  scanner_ok_ = ok;
}

void World::set_radio(bool ok)
{
  radio_ = ok;
}

bool World::request_warp()
{
  if (paused_ || warping_ || docking_ || lost_ != Lose::None)
    return false;
  if (circled_group_ >= 0 && warp_group(circled_group_)) {
    warping_ = true;
    warp_dest_ = -1;
    warp_group_ = circled_group_;
    warp_left_ = kWarpTime;
    arrived_ = false;
    energy_ = std::max(0.0, energy_ - kWarpCost);
    stick_x_ = 0;
    stick_y_ = 0;
    check_lose();
    if (lost_ != Lose::None) {
      warping_ = false;
      warp_left_ = 0;
      return false;
    }
    return true;
  }
  if (!warp_body(circled_))
    return false;
  warping_ = true;
  warp_dest_ = circled_;
  warp_group_ = -1;
  warp_left_ = kWarpTime;
  arrived_ = false;
  energy_ = std::max(0.0, energy_ - kWarpCost);
  stick_x_ = 0;
  stick_y_ = 0;
  check_lose();
  if (lost_ != Lose::None) {
    warping_ = false;
    warp_left_ = 0;
    return false;
  }
  return true;
}

bool World::consume_arrival()
{
  if (!arrived_)
    return false;
  arrived_ = false;
  return true;
}

void World::note_hit()
{
  if (lost_ != Lose::None)
    return;
  if (shields_)
    energy_ = std::max(0.0, energy_ - kHitShield);
  else {
    hull_ = std::max(0.0, hull_ - kHitHull);
    damage_system();
  }
  check_lose();
}

Group* World::fighting_group()
{
  if (location_group_ >= 0 && location_group_ < static_cast<int>(groups_.size())) {
    Group& group = groups_[static_cast<std::size_t>(location_group_)];
    if (group.alive)
      return &group;
    return nullptr;
  }
  for (Group& candidate : groups_) {
    if (candidate.alive && candidate.attacking && candidate.target == location_)
      return &candidate;
  }
  return nullptr;
}

void World::clear_group(Group& group)
{
  group.alive = false;
  group.attacking = false;
  group.command = false;
  group.command_hull = 0;
  ++groups_cleared_;
  group_cleared_ = true;
  if (location_group_ >= 0 && location_group_ < static_cast<int>(groups_.size()) &&
      groups_[static_cast<std::size_t>(location_group_)].id == group.id)
    location_group_ = -1;
  spawn_next_group();
}

void World::note_raiders(int left)
{
  Group* group = fighting_group();
  if (group == nullptr)
    return;
  group->raiders = std::max(0, left);
}

void World::note_saucers(int left)
{
  Group* group = fighting_group();
  if (group == nullptr)
    return;
  group->saucers = std::max(0, left);
}

void World::note_command(bool alive)
{
  Group* group = fighting_group();
  if (group == nullptr)
    return;
  group->command = alive;
  if (!alive)
    group->command_hull = 0;
  if (group->raiders <= 0 && group->saucers <= 0 && !group->command)
    clear_group(*group);
}

void World::note_command_hull(int hull)
{
  Group* group = fighting_group();
  if (group == nullptr)
    return;
  group->command_hull = std::max(0, hull);
  if (group->command_hull <= 0)
    group->command = false;
}

void World::note_group(int id, int raiders, int saucers, bool command, int command_hull)
{
  for (Group& group : groups_) {
    if (group.id != id || !group.alive)
      continue;
    group.raiders = std::max(0, raiders);
    group.saucers = std::max(0, saucers);
    group.command = command;
    group.command_hull = command ? std::max(0, command_hull) : 0;
    if (group.raiders <= 0 && group.saucers <= 0 && !group.command)
      clear_group(group);
    return;
  }
}

bool World::consume_group_cleared()
{
  if (!group_cleared_)
    return false;
  group_cleared_ = false;
  return true;
}

int World::add_group(int target, int raiders, int saucers, bool command, Vec2 pos)
{
  Group group;
  group.id = next_group_id_++;
  group.target = target;
  group.raiders = raiders;
  group.saucers = saucers;
  group.command = command;
  group.command_hull = command ? 3 : 0;
  group.attacking = false;
  group.alive = true;
  group.speed = kGroupSpeed;
  group.pos = pos;
  groups_.push_back(group);
  return static_cast<int>(groups_.size()) - 1;
}

void World::place_group(int index, Vec2 pos)
{
  if (index < 0 || index >= static_cast<int>(groups_.size()))
    return;
  groups_[static_cast<std::size_t>(index)].pos = pos;
  groups_[static_cast<std::size_t>(index)].attacking = false;
}

void World::set_group_attacking(int index, bool attacking)
{
  if (index < 0 || index >= static_cast<int>(groups_.size()))
    return;
  Group& group = groups_[static_cast<std::size_t>(index)];
  group.attacking = attacking;
  if (attacking)
    sync_attack_pos(group);
}

bool World::over_world() const
{
  if (location_group_ >= 0)
    return false;
  if (location_ < 0 || location_ >= static_cast<int>(bodies_.size()))
    return true;
  const BodyKind kind = bodies_[static_cast<std::size_t>(location_)].kind;
  return kind == BodyKind::World || kind == BodyKind::Moon;
}

Vec2 World::cutter() const
{
  if (location_group_ >= 0)
    return group_pos(location_group_);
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

Vec2 World::group_pos(int index) const
{
  const Group& group = groups_.at(static_cast<std::size_t>(index));
  if (group.attacking && group.target >= 0)
    return body_pos(group.target);
  return group.pos;
}

const Group* World::group_here() const
{
  if (location_group_ >= 0)
    return group_at(location_group_);
  for (const Group& group : groups_) {
    if (group.alive && group.attacking && group.target == location_)
      return &group;
  }
  return nullptr;
}

const Group* World::group_at(int index) const
{
  if (index < 0 || index >= static_cast<int>(groups_.size()))
    return nullptr;
  const Group& group = groups_[static_cast<std::size_t>(index)];
  if (!group.alive)
    return nullptr;
  return &group;
}

const Group* World::group_by_id(int id) const
{
  for (const Group& group : groups_) {
    if (group.alive && group.id == id)
      return &group;
  }
  return nullptr;
}

int World::cities_left() const
{
  int total = 0;
  for (const Body& body : bodies_) {
    if (body.kind == BodyKind::World || body.kind == BodyKind::Moon)
      total += std::max(0, body.cities);
  }
  return total;
}

int World::stations_left() const
{
  int total = 0;
  for (const Body& body : bodies_) {
    if (body.kind == BodyKind::Station && body.alive)
      ++total;
  }
  return total;
}

int World::raiders_at(int body) const
{
  int total = 0;
  for (const Group& group : groups_) {
    if (group.alive && group.attacking && group.target == body)
      total += group.raiders;
  }
  return total;
}

int World::saucers_at(int body) const
{
  int total = 0;
  for (const Group& group : groups_) {
    if (group.alive && group.attacking && group.target == body)
      total += group.saucers;
  }
  return total;
}

bool World::saucers_open() const
{
  return groups_cleared_ >= kDestroyerGate;
}

std::string World::place_name() const
{
  if (location_group_ >= 0) {
    const Group* group = group_at(location_group_);
    if (group != nullptr)
      return "GROUP " + std::to_string(group->id);
    return "OPEN SPACE";
  }
  return body(location_).name;
}

std::string World::chart_readout() const
{
  if (circled_group_ >= 0 && warp_group(circled_group_)) {
    const Group& group = groups_[static_cast<std::size_t>(circled_group_)];
    std::ostringstream out;
    out << "GROUP " << group.id << "  RAIDERS " << group.raiders << "  SAUCERS " << group.saucers;
    return out.str();
  }
  if (!chart_body(circled_))
    return "NO TARGET";
  const Body& target = body(circled_);
  std::ostringstream out;
  out << target.name;
  if (target.kind == BodyKind::World || target.kind == BodyKind::Moon)
    out << "  CITIES " << target.cities << "  RAIDERS " << raiders_at(circled_) << "  SAUCERS "
        << saucers_at(circled_);
  else if (target.kind == BodyKind::Station)
    out << (target.alive ? "  HARBOUR" : "  GONE");
  return out.str();
}

std::string World::chart_message() const
{
  if (lost_ != Lose::None)
    return lose_message();
  if (warping_)
    return "WARP";
  if (docking_)
    return "DOCKING";
  if (circled_group_ >= 0 && warp_group(circled_group_))
    return "GROUP " + std::to_string(groups_[static_cast<std::size_t>(circled_group_)].id);
  if (chart_body(circled_))
    return body(circled_).name;
  return "SYSTEM CHART";
}

std::string World::lose_message() const
{
  switch (lost_) {
    case Lose::Energy:
      return "ENERGY GONE";
    case Lose::Ship:
      return "SHIP DESTROYED";
    case Lose::Cities:
      return "CITIES GONE";
    case Lose::Stations:
      return "STATIONS GONE";
    case Lose::None:
      break;
  }
  return {};
}

std::string World::rank() const
{
  if (score_ >= 240000)
    return "FLEET MARSHAL";
  if (score_ >= 180000)
    return "MARSHAL";
  if (score_ >= 120000)
    return "ADMIRAL";
  if (score_ >= 70000)
    return "COMMODORE";
  if (score_ >= 40000)
    return "CAPTAIN";
  if (score_ >= 20000)
    return "COMMANDER";
  if (score_ >= 10000)
    return "LIEUTENANT";
  return "CADET";
}

void World::add_score(int points)
{
  if (points > 0)
    score_ += points;
}

void World::finish_score()
{
  if (scored_end_ || lost_ == Lose::None)
    return;
  scored_end_ = true;
  score_ += cities_left() * 2000;
}

void World::refresh_circled()
{
  circled_ = -1;
  circled_group_ = -1;
  double best = kCapture;
  for (int i = 0; i < static_cast<int>(bodies_.size()); ++i) {
    if (!chart_body(i))
      continue;
    const double d = dist(cursor_, body_pos(i));
    if (d <= best) {
      best = d;
      circled_ = i;
      circled_group_ = -1;
    }
  }
  if (!radio_)
    return;
  for (int i = 0; i < static_cast<int>(groups_.size()); ++i) {
    if (!warp_group(i))
      continue;
    const Group& group = groups_[static_cast<std::size_t>(i)];
    if (group.attacking)
      continue;
    const double d = dist(cursor_, group_pos(i));
    if (d < best) {
      best = d;
      circled_ = -1;
      circled_group_ = i;
    }
  }
}

void World::clamp_cursor()
{
  const double limit = kRim;
  const double r = std::sqrt(cursor_.x * cursor_.x + cursor_.y * cursor_.y);
  if (r > limit && r > 0.0) {
    cursor_.x *= limit / r;
    cursor_.y *= limit / r;
  }
}

bool World::warp_body(int index) const
{
  if (!chart_body(index))
    return false;
  return bodies_[static_cast<std::size_t>(index)].alive;
}

bool World::chart_body(int index) const
{
  if (index < 0 || index >= static_cast<int>(bodies_.size()))
    return false;
  const Body& target = bodies_[static_cast<std::size_t>(index)];
  return target.kind == BodyKind::World || target.kind == BodyKind::Moon ||
         target.kind == BodyKind::Station;
}

bool World::warp_group(int index) const
{
  if (index < 0 || index >= static_cast<int>(groups_.size()))
    return false;
  const Group& group = groups_[static_cast<std::size_t>(index)];
  return group.alive && !group.attacking;
}

void World::tick_groups(double dt)
{
  bool station_lost = false;
  for (Group& group : groups_) {
    if (!group.alive)
      continue;
    if (group.attacking) {
      sync_attack_pos(group);
      const bool defending =
          (location_group_ < 0 && location_ == group.target) ||
          (location_group_ >= 0 && location_group_ < static_cast<int>(groups_.size()) &&
           groups_[static_cast<std::size_t>(location_group_)].id == group.id);
      if (defending)
        continue;
      if (group.target >= 0 && group.target < static_cast<int>(bodies_.size())) {
        Body& target = bodies_[static_cast<std::size_t>(group.target)];
        if ((target.kind == BodyKind::World || target.kind == BodyKind::Moon) &&
            group.saucers > 0 && target.cities > 0) {
          group.city_wait += dt;
          while (group.city_wait >= kCityPeriod && target.cities > 0) {
            group.city_wait -= kCityPeriod;
            --target.cities;
          }
        } else if (target.kind == BodyKind::Station && target.alive) {
          group.station_wait += dt;
          if (group.station_wait >= kStationPeriod) {
            target.alive = false;
            group.alive = false;
            group.attacking = false;
            station_lost = true;
          }
        }
      }
      continue;
    }

    if (group.target < 0)
      continue;
    const Vec2 dest = body_pos(group.target);
    group.pos = step_toward(group.pos, dest, group.speed * dt);
    if (dist(group.pos, dest) <= 0.08) {
      group.attacking = true;
      group.city_wait = 0;
      group.station_wait = 0;
      sync_attack_pos(group);
    }
  }
  if (station_lost)
    spawn_next_group();
}

void World::retarget_empty_worlds()
{
  for (Group& group : groups_) {
    if (!group.alive || group.target < 0 || group.target >= static_cast<int>(bodies_.size()))
      continue;
    const Body& target = bodies_[static_cast<std::size_t>(group.target)];
    if ((target.kind == BodyKind::World || target.kind == BodyKind::Moon) && target.cities <= 0)
      retarget_group(group);
  }
}

void World::retarget_group(Group& group)
{
  const int next = pick_target();
  if (next < 0 || next == group.target) {
    group.alive = false;
    group.attacking = false;
    return;
  }
  group.target = next;
  group.attacking = false;
  group.city_wait = 0;
  group.station_wait = 0;
}

void World::tick_dock(double dt)
{
  dock_left_ -= dt;
  if (dock_left_ > 0.0)
    return;
  docking_ = false;
  dock_left_ = 0;
  energy_ = kMaxEnergy;
  hull_ = kMaxHull;
  repair_systems();
}

void World::drain(double dt)
{
  const double rate = kIdleDrain + (shields_ ? kShieldDrain : 0.0);
  energy_ = std::max(0.0, energy_ - rate * dt);
}

void World::check_lose()
{
  if (lost_ != Lose::None)
    return;
  if (energy_ <= 0.0)
    lost_ = Lose::Energy;
  else if (hull_ <= 0.0)
    lost_ = Lose::Ship;
  else if (cities_left() <= 0)
    lost_ = Lose::Cities;
  else if (stations_left() <= 0)
    lost_ = Lose::Stations;
  if (lost_ != Lose::None) {
    warping_ = false;
    warp_left_ = 0;
    docking_ = false;
    dock_left_ = 0;
    finish_score();
  }
}

void World::arrive_at(int body, int group)
{
  location_group_ = -1;
  if (group >= 0 && group < static_cast<int>(groups_.size()) &&
      groups_[static_cast<std::size_t>(group)].alive) {
    location_group_ = group;
    location_ = groups_[static_cast<std::size_t>(group)].target;
    cursor_ = group_pos(group);
    docking_ = false;
    return;
  }
  if (body >= 0 && body < static_cast<int>(bodies_.size())) {
    location_ = body;
    cursor_ = body_pos(location_);
    if (bodies_[static_cast<std::size_t>(location_)].kind == BodyKind::Station &&
        bodies_[static_cast<std::size_t>(location_)].alive)
      start_dock();
    else
      docking_ = false;
  }
}

void World::start_dock()
{
  docking_ = true;
  dock_left_ = kDockTime;
}

void World::sync_attack_pos(Group& group)
{
  if (group.target >= 0)
    group.pos = body_pos(group.target);
}

void World::spawn_next_group()
{
  auto spawn_one = [this]() -> bool {
    const int target = pick_target();
    if (target < 0)
      return false;
    const bool with_saucers = saucers_open();
    Group group;
    group.id = next_group_id_++;
    group.target = target;
    group.raiders = 3 + (groups_cleared_ % 3);
    group.saucers = with_saucers ? 1 + (groups_cleared_ % 2) : 0;
    group.command = true;
    group.command_hull = 3;
    group.attacking = false;
    group.alive = true;
    group.speed = kGroupSpeed + 0.03 * static_cast<double>(groups_cleared_);
    group.pos = rim_point(spawn_salt_++);
    groups_.push_back(group);
    return true;
  };

  if (live_groups() < kChartCap && !spawn_one())
    return;
  const int want = wanted_groups();
  while (live_groups() < want && live_groups() < kChartCap) {
    if (!spawn_one())
      return;
  }
}

void World::damage_system()
{
  int choices[4];
  int count = 0;
  if (engines_ok_)
    choices[count++] = 0;
  if (weapons_ok_)
    choices[count++] = 1;
  if (scanner_ok_)
    choices[count++] = 2;
  if (radio_)
    choices[count++] = 3;
  if (count == 0)
    return;
  const int pick = choices[damage_salt_++ % count];
  if (pick == 0)
    engines_ok_ = false;
  else if (pick == 1)
    weapons_ok_ = false;
  else if (pick == 2)
    scanner_ok_ = false;
  else
    radio_ = false;
}

void World::repair_systems()
{
  engines_ok_ = true;
  weapons_ok_ = true;
  scanner_ok_ = true;
  radio_ = true;
}

int World::live_groups() const
{
  int live = 0;
  for (const Group& group : groups_) {
    if (group.alive)
      ++live;
  }
  return live;
}

int World::wanted_groups() const
{
  if (groups_cleared_ >= 4)
    return kChartCap;
  if (groups_cleared_ >= 2)
    return 3;
  return 2;
}

int World::pick_target()
{
  std::vector<int> choices;
  for (int i = 0; i < static_cast<int>(bodies_.size()); ++i) {
    const Body& body = bodies_[static_cast<std::size_t>(i)];
    if (!body.alive)
      continue;
    if ((body.kind == BodyKind::World || body.kind == BodyKind::Moon) && body.cities > 0)
      choices.push_back(i);
    else if (body.kind == BodyKind::Station)
      choices.push_back(i);
  }
  if (choices.empty())
    return -1;
  return choices[static_cast<std::size_t>(spawn_salt_ % static_cast<int>(choices.size()))];
}

Vec2 World::rim_point(int salt) const
{
  const double angle = 0.70 * static_cast<double>(salt) + 0.35;
  return {kRim * std::cos(angle), kRim * std::sin(angle)};
}

}  // namespace space_patrol
