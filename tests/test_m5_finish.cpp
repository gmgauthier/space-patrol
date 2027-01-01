/* SPDX-License-Identifier: Unlicense */

#include "battle.hpp"
#include "settings.hpp"
#include "world.hpp"
#include "check.hpp"

#include <glib.h>

#include <string>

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

int fire_at(space_patrol::Battle& battle, double x)
{
  battle.clear_raiders();
  battle.add_raider(x, 0.0, 2.4);
  battle.note_fire();
  for (int i = 0; i < 40 && battle.hits() == 0; ++i)
    battle.tick(0.05);
  return battle.hits();
}

}  // namespace

int main()
{
  space_patrol::World world;
  world.reset();
  CHECK(world.engines_ok());
  CHECK(world.weapons_ok());
  CHECK(world.scanner_ok());
  CHECK(world.radio());

  world.set_shields(false);
  world.set_hull(80.0);
  world.note_hit();
  CHECK(world.hull() < 80.0);
  CHECK(!world.engines_ok() || !world.weapons_ok() || !world.scanner_ok() || !world.radio());

  world.note_hit();
  world.note_hit();
  world.note_hit();
  CHECK(!world.engines_ok());
  CHECK(!world.weapons_ok());
  CHECK(!world.scanner_ok());
  CHECK(!world.radio());

  const space_patrol::Vec2 station = world.body_pos(space_patrol::World::kFirstStation);
  world.set_cursor(station.x, station.y);
  CHECK(world.request_warp());
  finish_warp(world);
  CHECK(world.consume_arrival());
  finish_dock(world);
  CHECK(world.engines_ok());
  CHECK(world.weapons_ok());
  CHECK(world.scanner_ok());
  CHECK(world.radio());
  CHECK(world.hull() == space_patrol::World::kMaxHull);

  world.reset();
  world.set_radio(false);
  CHECK(!world.radio());
  world.set_cursor(world.group_pos(1).x, world.group_pos(1).y);
  CHECK(world.circled_group() < 0);

  space_patrol::Battle battle;
  battle.reset(5);
  battle.begin_fight(0, 0, false);
  battle.set_scanner_ok(true);
  CHECK(fire_at(battle, 0.20) == 1);

  battle.reset(5);
  battle.begin_fight(0, 0, false);
  battle.set_scanner_ok(false);
  CHECK(fire_at(battle, 0.20) == 0);

  battle.reset(6);
  battle.set_engines_ok(true);
  battle.set_speed_input(1);
  for (int i = 0; i < 10; ++i)
    battle.tick(0.05);
  const double healthy = battle.speed();
  battle.reset(6);
  battle.set_engines_ok(false);
  battle.set_speed_input(1);
  for (int i = 0; i < 10; ++i)
    battle.tick(0.05);
  CHECK(battle.speed() < healthy);

  battle.reset(7);
  battle.set_weapons_ok(false);
  battle.note_fire();
  CHECK(battle.pulses().empty());

  gchar* dir = g_dir_make_tmp("space-patrol-m5-XXXXXX", nullptr);
  CHECK(dir != nullptr);
  const std::string path = std::string(dir) + "/space-patrol.ini";
  space_patrol::Settings settings;
  settings.high_score = 8800;
  settings.have_size = true;
  settings.width = 900;
  settings.height = 700;
  settings.have_position = true;
  settings.x = 120;
  settings.y = 80;
  settings.save(path);
  space_patrol::Settings loaded;
  loaded.load(path);
  CHECK(loaded.high_score == 8800);
  CHECK(loaded.have_size);
  CHECK(loaded.width == 900);
  CHECK(loaded.height == 700);
  CHECK(loaded.have_position);
  CHECK(loaded.x == 120);
  CHECK(loaded.y == 80);
  CHECK(!loaded.muted);
  settings.muted = true;
  settings.save(path);
  loaded.load(path);
  CHECK(loaded.muted);
  CHECK(loaded.high_score == 8800);
  g_free(dir);

  return suite_test::done("m5-finish");
}
