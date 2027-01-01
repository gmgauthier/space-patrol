/* SPDX-License-Identifier: Unlicense */

#include "world.hpp"
#include "check.hpp"

#include <cmath>
#include <string>

namespace {

void finish_warp(space_patrol::World& world)
{
  for (int i = 0; i < 80 && world.warping(); ++i)
    world.tick(0.05);
}

}  // namespace

int main()
{
  space_patrol::World world;
  world.reset();

  CHECK(world.bodies().size() == 8);
  CHECK(std::string(world.body(0).name) == "HELIOS");
  CHECK(std::string(world.body(1).name) == "NIVAL");
  CHECK(std::string(world.body(2).name) == "DUNE");
  CHECK(std::string(world.body(3).name) == "VALE");
  CHECK(std::string(world.body(4).name) == "PELLA");
  CHECK(world.body(4).parent == space_patrol::World::kVale);
  CHECK(world.body(5).kind == space_patrol::BodyKind::Station);
  CHECK(world.body(6).kind == space_patrol::BodyKind::Station);
  CHECK(world.body(7).kind == space_patrol::BodyKind::Station);
  CHECK(world.location() == space_patrol::World::kVale);
  CHECK(world.over_world());
  CHECK(world.place_name() == "VALE");
  CHECK(world.energy() == space_patrol::World::kMaxEnergy);

  const space_patrol::Vec2 vale = world.body_pos(space_patrol::World::kVale);
  world.set_cursor(vale.x, vale.y);
  CHECK(world.circled() == space_patrol::World::kVale);
  CHECK(world.chart_readout().find("CITIES 6") != std::string::npos);
  CHECK(world.request_warp());
  CHECK(world.warping());
  CHECK(world.chart_message() == "WARP");
  finish_warp(world);
  CHECK(!world.warping());
  CHECK(world.consume_arrival());
  CHECK(world.location() == space_patrol::World::kVale);
  CHECK(world.over_world());
  CHECK(world.energy() == space_patrol::World::kMaxEnergy - space_patrol::World::kWarpCost);

  world.reset();
  const space_patrol::Vec2 station = world.body_pos(space_patrol::World::kFirstStation);
  world.set_cursor(station.x, station.y);
  CHECK(world.circled() == space_patrol::World::kFirstStation);
  CHECK(world.chart_readout().find("HARBOUR") != std::string::npos);
  CHECK(world.request_warp());
  finish_warp(world);
  CHECK(world.consume_arrival());
  CHECK(world.location() == space_patrol::World::kFirstStation);
  CHECK(!world.over_world());
  CHECK(world.place_name() == "STATION A");

  world.reset();
  world.set_cursor(0.0, 0.0);
  CHECK(world.circled() < 0);
  CHECK(world.chart_readout() == "NO TARGET");
  CHECK(!world.request_warp());
  CHECK(!world.warping());
  CHECK(world.location() == space_patrol::World::kVale);
  CHECK(world.energy() == space_patrol::World::kMaxEnergy);

  world.reset();
  const space_patrol::Vec2 before = world.body_pos(1);
  world.tick(0.50);
  const space_patrol::Vec2 after = world.body_pos(1);
  CHECK(std::hypot(after.x - before.x, after.y - before.y) > 0.01);

  world.set_paused(true);
  const space_patrol::Vec2 paused = world.body_pos(1);
  world.tick(0.50);
  const space_patrol::Vec2 still = world.body_pos(1);
  CHECK(still.x == paused.x);
  CHECK(still.y == paused.y);

  return suite_test::done("m1-chart");
}
