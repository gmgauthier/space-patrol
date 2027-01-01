/* SPDX-License-Identifier: Unlicense */

#include "playfield.hpp"
#include "check.hpp"

#include <gtkmm.h>

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);

  space_patrol::Playfield field;
  field.new_run();
  CHECK(field.world().location() == space_patrol::World::kVale);
  CHECK(field.battle().raiders_alive() == 5);
  CHECK(field.battle().engaged());

  const int dune = 2;
  CHECK(!field.world().groups()[1].attacking);
  const space_patrol::Vec2 dune_pos = field.world().body_pos(dune);
  field.world().set_cursor(dune_pos.x, dune_pos.y);
  CHECK(field.world().circled() == dune);
  CHECK(field.world().request_warp());
  for (int i = 0; i < 80 && field.world().warping(); ++i)
    field.tick(0.05);
  CHECK(!field.world().warping());
  CHECK(field.world().location() == dune);
  CHECK(field.world().group_here() == nullptr);
  CHECK(field.battle().raiders_alive() == 0);
  CHECK(!field.battle().engaged());

  bool arrived = false;
  for (int i = 0; i < 800 && !arrived; ++i) {
    field.tick(0.05);
    arrived = field.world().groups()[1].attacking;
  }
  CHECK(arrived);
  CHECK(field.world().raiders_at(dune) == 3);
  CHECK(field.world().group_here() != nullptr);
  CHECK(field.battle().engaged());
  CHECK(field.battle().raiders_alive() == 3);

  field.tick(0.05);
  CHECK(field.battle().raiders_alive() == 3);
  CHECK(field.battle().engaged());

  return suite_test::done("meet-group");
}
