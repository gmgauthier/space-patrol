/* SPDX-License-Identifier: Unlicense */

#include "world.hpp"
#include "check.hpp"

namespace {

void finish_warp(space_patrol::World& world)
{
  for (int i = 0; i < 80 && world.warping(); ++i)
    world.tick(0.05);
}

void finish_dock(space_patrol::World& world)
{
  for (int i = 0; i < 80 && world.docking(); ++i)
    world.tick(0.05);
}

}  // namespace

int main()
{
  space_patrol::World world;
  world.reset();
  CHECK(world.groups().size() >= 2);
  CHECK(world.group_here() != nullptr);
  CHECK(world.raiders_at(space_patrol::World::kVale) == 5);
  CHECK(world.lost() == space_patrol::Lose::None);

  world.reset();
  world.set_shields(true);
  world.set_energy(0.20);
  world.tick(1.0);
  CHECK(world.lost() == space_patrol::Lose::Energy);
  CHECK(world.lose_message() == "ENERGY GONE");

  world.reset();
  world.set_shields(false);
  world.set_hull(10.0);
  world.note_hit();
  CHECK(world.hull() <= 0.0);
  CHECK(world.lost() == space_patrol::Lose::Ship);
  CHECK(world.lose_message() == "SHIP DESTROYED");

  world.reset();
  const space_patrol::Vec2 harbour = world.body_pos(space_patrol::World::kFirstStation);
  world.set_cursor(harbour.x, harbour.y);
  CHECK(world.request_warp());
  finish_warp(world);
  CHECK(world.consume_arrival());
  finish_dock(world);
  for (int i = 1; i <= 4; ++i) {
    while (world.body(i).cities > 0) {
      const int group = world.add_group(i, 0, 1, false, world.body_pos(i));
      world.set_group_attacking(group, true);
      world.tick(space_patrol::World::kCityPeriod);
    }
  }
  CHECK(world.cities_left() == 0);
  CHECK(world.lost() == space_patrol::Lose::Cities);
  CHECK(world.lose_message() == "CITIES GONE");

  world.reset();
  for (int i = 0; i < 3; ++i) {
    const int station = space_patrol::World::kFirstStation + i;
    const int group = world.add_group(station, 1, 0, false, world.body_pos(station));
    world.set_group_attacking(group, true);
    world.tick(space_patrol::World::kStationPeriod);
  }
  CHECK(world.stations_left() == 0);
  CHECK(world.lost() == space_patrol::Lose::Stations);
  CHECK(world.lose_message() == "STATIONS GONE");

  world.reset();
  world.set_energy(40.0);
  world.set_hull(35.0);
  world.set_shields(false);
  const space_patrol::Vec2 station = world.body_pos(space_patrol::World::kFirstStation);
  world.set_cursor(station.x, station.y);
  CHECK(world.circled() == space_patrol::World::kFirstStation);
  CHECK(world.request_warp());
  finish_warp(world);
  CHECK(world.consume_arrival());
  CHECK(world.location() == space_patrol::World::kFirstStation);
  CHECK(world.docking());
  finish_dock(world);
  CHECK(!world.docking());
  CHECK(world.energy() == space_patrol::World::kMaxEnergy);
  CHECK(world.hull() == space_patrol::World::kMaxHull);

  world.reset();
  const int dune = 2;
  const int before = world.body(dune).cities;
  const int group = world.add_group(dune, 0, 2, false, world.body_pos(dune));
  world.set_group_attacking(group, true);
  CHECK(world.location() == space_patrol::World::kVale);
  world.tick(space_patrol::World::kCityPeriod);
  CHECK(world.body(dune).cities == before - 1);
  CHECK(world.location() == space_patrol::World::kVale);

  world.reset();
  const space_patrol::Vec2 start = world.group_pos(1);
  world.tick(1.0);
  const space_patrol::Vec2 moved = world.group_pos(1);
  CHECK(moved.x != start.x || moved.y != start.y);

  world.reset();
  CHECK(world.groups()[1].target == 2);
  CHECK(!world.groups()[1].attacking);
  bool dune_arrived = false;
  for (int i = 0; i < 800 && !dune_arrived; ++i) {
    world.tick(0.05);
    dune_arrived = world.groups()[1].attacking;
  }
  CHECK(dune_arrived);
  CHECK(world.raiders_at(2) == 3);

  world.reset();
  const int pella = 4;
  const int pella_group = world.add_group(pella, 0, 1, false, space_patrol::Vec2{4.0, 0.0});
  bool pella_arrived = false;
  for (int i = 0; i < 800 && !pella_arrived; ++i) {
    world.tick(0.05);
    pella_arrived = world.groups()[static_cast<std::size_t>(pella_group)].attacking;
  }
  CHECK(pella_arrived);
  const int pella_cities = world.body(pella).cities;
  world.tick(space_patrol::World::kCityPeriod);
  CHECK(world.body(pella).cities == pella_cities - 1);

  world.reset();
  const space_patrol::Vec2 dune_now = world.body_pos(2);
  world.place_group(1, space_patrol::Vec2{dune_now.x + 0.20, dune_now.y});
  const space_patrol::Vec2 inbound = world.group_pos(1);
  world.set_cursor(inbound.x, inbound.y);
  CHECK(world.circled_group() == 1);
  CHECK(world.request_warp());
  CHECK(world.energy() == space_patrol::World::kMaxEnergy - space_patrol::World::kWarpCost);
  finish_warp(world);
  CHECK(world.consume_arrival());
  CHECK(world.groups()[1].attacking);
  CHECK(world.location_group() == 1);
  CHECK(world.location() == 2);
  CHECK(world.group_here() != nullptr);
  CHECK(world.energy() == space_patrol::World::kMaxEnergy - space_patrol::World::kWarpCost);

  return suite_test::done("m3-campaign");
}
