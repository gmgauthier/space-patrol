/* SPDX-License-Identifier: Unlicense */

#include "battle.hpp"
#include "starfield.hpp"
#include "check.hpp"

namespace {

void tick_until_idle(space_patrol::Battle& battle)
{
  for (int i = 0; i < 80 && !battle.pulses().empty(); ++i)
    battle.tick(0.05);
}

}  // namespace

int main()
{
  space_patrol::Battle battle;
  battle.reset(3);
  CHECK(battle.raiders_alive() == space_patrol::Battle::kOpeningRaiders);
  CHECK(battle.message() == "ORBIT VALE");
  CHECK(!battle.pack_cleared());

  battle.clear_raiders();
  battle.add_raider(0.0, 0.0, 2.4);
  CHECK(battle.raiders_alive() == 1);
  CHECK(!battle.pack_cleared());
  battle.note_fire();
  for (int i = 0; i < 40 && battle.hits() == 0; ++i)
    battle.tick(0.05);
  CHECK(battle.hits() == 1);
  CHECK(battle.misses() == 0);
  CHECK(battle.raiders_alive() == 0);
  CHECK(battle.pack_cleared());
  CHECK(battle.message() == "RAIDERS CLEAR");

  battle.reset(3);
  battle.clear_raiders();
  battle.add_raider(1.8, 1.0, 4.2);
  battle.note_fire();
  tick_until_idle(battle);
  CHECK(battle.hits() == 0);
  CHECK(battle.misses() == 1);
  CHECK(battle.raiders_alive() == 1);
  CHECK(!battle.pack_cleared());

  battle.reset(3);
  battle.clear_raiders();
  battle.set_fire_held(true);
  for (int i = 0; i < 50 && !battle.overheated(); ++i)
    battle.tick(0.05);
  CHECK(battle.overheated());
  CHECK(battle.heat() >= space_patrol::Battle::kOverheat);
  CHECK(battle.message() == "LASERS HOT");
  battle.set_fire_held(false);
  for (int i = 0; i < 80 && battle.overheated() && !battle.pulses().empty(); ++i)
    battle.tick(0.05);
  CHECK(battle.overheated());
  CHECK(battle.pulses().empty());
  const int hits_before = battle.hits();
  battle.add_raider(0.0, 0.0, 2.2);
  battle.note_fire();
  CHECK(!battle.pulses().empty());
  CHECK(battle.pulses().back().misfire);
  tick_until_idle(battle);
  CHECK(battle.hits() == hits_before);
  CHECK(battle.raiders_alive() == 1);

  battle.reset(5);
  battle.set_speed_input(1);
  bool recycled = false;
  for (int i = 0; i < 80; ++i) {
    battle.tick(0.10);
    for (const auto& star : battle.starfield().stars()) {
      CHECK(star.z >= space_patrol::Starfield::kNear);
      if (star.z > space_patrol::Starfield::kFar - 0.01)
        recycled = true;
    }
  }
  CHECK(recycled);
  CHECK(battle.speed() > space_patrol::Battle::kCruise);

  battle.reset(3);
  const double raider_z = battle.raiders().front().z;
  battle.toggle_pause();
  battle.tick(0.40);
  CHECK(battle.raiders().front().z == raider_z);
  CHECK(battle.message() == "GAME PAUSED");

  return suite_test::done("m2-fight");
}
