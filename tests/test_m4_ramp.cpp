/* SPDX-License-Identifier: Unlicense */

#include "battle.hpp"
#include "settings.hpp"
#include "world.hpp"
#include "check.hpp"

#include <glib.h>

#include <string>

namespace {

void kill_on_axis(space_patrol::Battle& battle)
{
  battle.clear_raiders();
  battle.add_raider(0.0, 0.0, 2.4);
  battle.note_fire();
  for (int i = 0; i < 40 && battle.hits() == 0; ++i)
    battle.tick(0.05);
}

void kill_command(space_patrol::Battle& battle)
{
  for (int n = 0; n < 400 && battle.command_alive(); ++n) {
    const double x = battle.command().x;
    if (x > 0.08)
      battle.set_yaw_input(1);
    else if (x < -0.08)
      battle.set_yaw_input(-1);
    else
      battle.set_yaw_input(0);
    if (!battle.overheated() && battle.heat() < 0.70)
      battle.note_fire();
    battle.tick(0.05);
  }
  battle.set_yaw_input(0);
}

void clear_here(space_patrol::World& world)
{
  world.note_raiders(0);
  world.note_saucers(0);
  world.note_command(false);
}

}  // namespace

int main()
{
  space_patrol::Battle battle;
  battle.reset(3);
  battle.begin_fight(1, 0, true);
  CHECK(battle.raiders_alive() == 1);
  CHECK(!battle.command_alive());
  kill_on_axis(battle);
  CHECK(battle.raiders_alive() == 0);
  for (int i = 0; i < 8 && !battle.command_alive(); ++i)
    battle.tick(0.05);
  CHECK(battle.command_alive());
  CHECK(!battle.fight_cleared());
  CHECK(battle.ion_cannon());
  CHECK(battle.message() == "COMMAND SHIP");
  kill_command(battle);
  CHECK(!battle.command_alive());
  CHECK(battle.take_command_kills() == 1);
  for (int i = 0; i < 12; ++i)
    battle.tick(0.05);
  CHECK(!battle.command_alive());
  CHECK(battle.command().hull <= 0);
  CHECK(battle.fight_cleared());
  CHECK(battle.message() == "GROUP CLEAR");
  CHECK(battle.take_command_kills() == 0);

  battle.reset(4);
  battle.begin_fight(0, 1, true);
  CHECK(battle.saucers_alive() == 1);
  CHECK(battle.ion_cannon());

  space_patrol::World world;
  world.reset();
  CHECK(!world.saucers_open());
  CHECK(world.groups().front().command);
  CHECK(world.groups()[1].saucers == 0);
  clear_here(world);
  CHECK(world.groups_cleared() == 1);
  CHECK(world.consume_group_cleared());

  for (int n = 0; n < 2; ++n) {
    const int group = world.add_group(space_patrol::World::kVale, 1, 0, true, world.body_pos(3));
    world.set_group_attacking(group, true);
    clear_here(world);
  }
  CHECK(world.groups_cleared() == 3);
  CHECK(world.saucers_open());

  bool saw_saucers = false;
  bool faster = false;
  int live = 0;
  for (const auto& group : world.groups()) {
    if (!group.alive)
      continue;
    ++live;
    if (group.saucers > 0)
      saw_saucers = true;
    if (group.speed > space_patrol::World::kGroupSpeed)
      faster = true;
  }
  CHECK(live <= space_patrol::World::kChartCap);
  CHECK(live >= 3);
  CHECK(saw_saucers);
  CHECK(faster);

  world.reset();
  world.add_score(100);
  world.add_score(500);
  world.add_score(5000);
  CHECK(world.score() == 5600);
  CHECK(world.rank() == "CADET");
  world.add_score(4400);
  CHECK(world.rank() == "LIEUTENANT");
  world.set_energy(0.0);
  CHECK(world.lost() == space_patrol::Lose::Energy);
  CHECK(world.score() == 5600 + 4400 + world.cities_left() * 2000);

  gchar* dir = g_dir_make_tmp("space-patrol-m4-XXXXXX", nullptr);
  CHECK(dir != nullptr);
  const std::string path = std::string(dir) + "/space-patrol.ini";
  space_patrol::Settings settings;
  settings.high_score = 12340;
  settings.save(path);
  space_patrol::Settings loaded;
  loaded.load(path);
  CHECK(loaded.high_score == 12340);
  CHECK(!loaded.muted);
  settings.muted = true;
  settings.save(path);
  loaded.load(path);
  CHECK(loaded.muted);
  g_free(dir);

  return suite_test::done("m4-ramp");
}
