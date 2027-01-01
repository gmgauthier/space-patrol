/* SPDX-License-Identifier: Unlicense */

#include "battle.hpp"
#include "playfield.hpp"
#include "world.hpp"
#include "check.hpp"

#include <gdk/gdkkeysyms.h>
#include <gtkmm.h>

namespace {

class ChartField : public space_patrol::Playfield {
 public:
  void open_chart()
  {
    GdkEventKey space{};
    space.type = GDK_KEY_PRESS;
    space.keyval = GDK_KEY_space;
    on_key_press_event(&space);
  }

  void press_w()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_w;
    on_key_press_event(&key);
  }

  void press_s()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_s;
    on_key_press_event(&key);
  }
};

void finish_warp(space_patrol::Playfield& field)
{
  for (int i = 0; i < 80 && field.world().warping(); ++i)
    field.tick(0.05);
}

void finish_dock(space_patrol::Playfield& field)
{
  for (int i = 0; i < 80 && field.world().docking(); ++i)
    field.tick(0.05);
}

int live_groups(const space_patrol::World& world)
{
  int live = 0;
  for (const auto& group : world.groups()) {
    if (group.alive)
      ++live;
  }
  return live;
}

void aim_and_fire(space_patrol::Battle& battle, double x)
{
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

void hit_saucer_once(space_patrol::Battle& battle)
{
  const int hits_before = battle.hits();
  for (int n = 0; n < 400 && battle.hits() == hits_before; ++n) {
    if (battle.saucers().empty() || !battle.saucers().front().alive)
      break;
    aim_and_fire(battle, battle.saucers().front().x);
  }
  battle.set_yaw_input(0);
}

void hit_command_once(space_patrol::Battle& battle)
{
  const int hits_before = battle.hits();
  for (int n = 0; n < 400 && battle.hits() == hits_before && battle.command_alive(); ++n)
    aim_and_fire(battle, battle.command().x);
  battle.set_yaw_input(0);
}

}  // namespace

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);

  space_patrol::World world;
  world.reset();
  const int vale_second =
      world.add_group(space_patrol::World::kVale, 4, 0, true, world.body_pos(3));
  world.set_group_attacking(vale_second, true);
  CHECK(world.raiders_at(space_patrol::World::kVale) == 9);
  world.note_raiders(0);
  world.note_saucers(0);
  world.note_command(false);
  CHECK(world.groups_cleared() == 1);
  CHECK(world.groups()[static_cast<std::size_t>(vale_second)].alive);
  CHECK(world.groups()[static_cast<std::size_t>(vale_second)].raiders == 4);

  space_patrol::Playfield field;
  field.new_run();
  const int extra = field.world().add_group(space_patrol::World::kVale, 4, 0, true,
                                            field.world().body_pos(3));
  field.world().set_group_attacking(extra, true);
  field.world().note_group(field.world().groups().front().id, 0, 0, false, 0);
  CHECK(field.world().groups_cleared() == 1);
  const space_patrol::Vec2 station =
      field.world().body_pos(space_patrol::World::kFirstStation);
  field.world().set_cursor(station.x, station.y);
  CHECK(field.world().request_warp());
  finish_warp(field);
  CHECK(field.world().groups()[static_cast<std::size_t>(extra)].alive);
  CHECK(field.world().groups()[static_cast<std::size_t>(extra)].raiders == 4);
  CHECK(field.world().score() == 0);

  field.reset();
  CHECK(field.battle().raiders_alive() == 5);
  field.world().set_cursor(station.x, station.y);
  CHECK(field.world().request_warp());
  finish_warp(field);
  finish_dock(field);
  const space_patrol::Vec2 vale = field.world().body_pos(space_patrol::World::kVale);
  field.world().set_cursor(vale.x, vale.y);
  CHECK(field.world().request_warp());
  finish_warp(field);
  CHECK(field.world().location() == space_patrol::World::kVale);
  CHECK(field.battle().raiders_alive() == 5);

  space_patrol::Battle hull_battle;
  hull_battle.reset(2);
  hull_battle.begin_fight(0, 0, true, 1);
  CHECK(hull_battle.command_alive());
  CHECK(hull_battle.command_hull() == 1);

  world.reset();
  const int before_live = live_groups(world);
  const int station_group =
      world.add_group(space_patrol::World::kFirstStation, 1, 0, false,
                      world.body_pos(space_patrol::World::kFirstStation));
  world.set_group_attacking(station_group, true);
  world.tick(space_patrol::World::kStationPeriod);
  CHECK(!world.body(space_patrol::World::kFirstStation).alive);
  CHECK(live_groups(world) > before_live);

  world.reset();
  const int dune = 2;
  while (world.body(dune).cities > 0) {
    const int group = world.add_group(dune, 0, 1, false, world.body_pos(dune));
    world.set_group_attacking(group, true);
    world.tick(space_patrol::World::kCityPeriod);
  }
  CHECK(world.body(dune).cities == 0);
  bool stuck = false;
  for (const auto& group : world.groups()) {
    if (group.alive && group.attacking && group.target == dune)
      stuck = true;
  }
  CHECK(!stuck);

  space_patrol::Battle battle;
  battle.reset(8);
  battle.begin_fight(0, 1, true);
  CHECK(battle.ion_cannon());
  CHECK(battle.saucers_alive() == 1);
  CHECK(battle.saucers().front().shields_up);
  CHECK(battle.saucers().front().hull == space_patrol::Battle::kSaucerHull);
  hit_saucer_once(battle);
  CHECK(battle.hits() == 1);
  CHECK(battle.saucers_alive() == 1);
  CHECK(battle.saucers().front().hull == 1);
  CHECK(battle.take_saucer_kills() == 0);
  hit_saucer_once(battle);
  CHECK(battle.hits() == 2);
  CHECK(battle.saucers_alive() == 0);
  CHECK(battle.take_saucer_kills() == 1);

  battle.reset(9);
  battle.begin_fight(0, 0, true);
  CHECK(battle.command_alive());
  CHECK(battle.command_hull() == space_patrol::Battle::kCommandHull);
  hit_command_once(battle);
  CHECK(battle.command_alive());
  CHECK(battle.command_hull() == 2);
  hit_command_once(battle);
  CHECK(battle.command_alive());
  CHECK(battle.command_hull() == 1);
  hit_command_once(battle);
  CHECK(!battle.command_alive());
  CHECK(battle.take_command_kills() == 1);

  ChartField chart;
  chart.new_run();
  chart.open_chart();
  CHECK(chart.battle().view() == space_patrol::View::Chart);
  chart.press_w();
  CHECK(!chart.battle().bomb_sight());
  chart.open_chart();
  CHECK(chart.battle().view() == space_patrol::View::Cockpit);
  chart.press_w();
  CHECK(chart.battle().bomb_sight());

  chart.reset();
  chart.world().set_radio(false);
  chart.press_s();
  chart.tick(0.05);
  CHECK(chart.battle().message() == "SHIELDS DOWN");

  chart.reset();
  chart.world().set_energy(0.0);
  chart.tick(0.05);
  CHECK(chart.world().lost() == space_patrol::Lose::Energy);
  CHECK(chart.battle().raiders_alive() == 0);
  CHECK(!chart.battle().engaged());

  return suite_test::done("playtest");
}
