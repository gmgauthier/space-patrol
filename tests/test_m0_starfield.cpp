/* SPDX-License-Identifier: Unlicense */

#include "battle.hpp"
#include "starfield.hpp"
#include "check.hpp"

int main()
{
  space_patrol::Starfield field;
  field.reset(7);
  CHECK(static_cast<int>(field.stars().size()) == space_patrol::Starfield::kCount);

  const double z0 = field.mean_z();
  field.tick(0.20, 2.0, 0.0, 0.0);
  CHECK(field.mean_z() < z0);

  field.reset(7);
  const double x0 = field.mean_screen_x(800, 600);
  field.tick(0.20, 0.0, 1.2, 0.0);
  CHECK(field.mean_screen_x(800, 600) < x0);

  field.reset(7);
  const double y0 = field.mean_screen_y(800, 600);
  field.tick(0.20, 0.0, 0.0, 1.2);
  CHECK(field.mean_screen_y(800, 600) > y0);

  field.reset(11);
  bool recycled = false;
  for (int i = 0; i < 80; ++i) {
    field.tick(0.10, 3.0, 0.0, 0.0);
    for (const auto& star : field.stars()) {
      CHECK(star.z >= space_patrol::Starfield::kNear);
      if (star.z > space_patrol::Starfield::kFar - 0.01)
        recycled = true;
    }
  }
  CHECK(recycled);

  space_patrol::Battle battle;
  battle.reset(3);
  CHECK(battle.over_world());
  CHECK(battle.message() == "ORBIT VALE");
  const double cruise_z = battle.starfield().mean_z();
  battle.set_speed_input(1);
  battle.tick(0.25);
  CHECK(battle.speed() > space_patrol::Battle::kCruise);
  CHECK(battle.starfield().mean_z() < cruise_z);

  battle.reset(3);
  const double yaw_x = battle.starfield().mean_screen_x(800, 600);
  battle.set_yaw_input(1);
  battle.tick(0.25);
  CHECK(battle.starfield().mean_screen_x(800, 600) < yaw_x);

  battle.toggle_pause();
  const double paused_z = battle.starfield().mean_z();
  battle.tick(0.40);
  CHECK(battle.starfield().mean_z() == paused_z);
  CHECK(battle.message() == "GAME PAUSED");

  battle.toggle_pause();
  battle.toggle_view();
  CHECK(battle.view() == space_patrol::View::Chart);
  CHECK(battle.message() == "SYSTEM CHART");

  return suite_test::done("m0-starfield");
}
