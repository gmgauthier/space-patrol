/* SPDX-License-Identifier: Unlicense */

#include "joystick.hpp"
#include "playfield.hpp"
#include "check.hpp"

#include <gtkmm.h>

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);

  space_patrol::Joystick stick("/no/such/space-patrol-js");
  stick.poll();
  CHECK(!stick.open());
  CHECK(stick.yaw() == 0);
  CHECK(stick.vert() == 0);
  CHECK(!stick.fire());

  stick.apply_axis(0, 2000);
  stick.apply_axis(1, -2000);
  CHECK(stick.yaw() == 0);
  CHECK(stick.vert() == 0);

  stick.apply_axis(0, 20000);
  CHECK(stick.yaw() == 1);
  stick.apply_axis(0, -20000);
  CHECK(stick.yaw() == -1);
  stick.apply_axis(0, 0);
  CHECK(stick.yaw() == 0);

  stick.apply_axis(1, -20000);
  CHECK(stick.vert() == 1);
  stick.apply_axis(1, 20000);
  CHECK(stick.vert() == -1);
  stick.apply_axis(1, 0);
  CHECK(stick.vert() == 0);

  stick.apply_button(0, true);
  CHECK(stick.fire());
  stick.apply_button(1, true);
  CHECK(stick.fire());
  stick.apply_button(0, false);
  CHECK(!stick.fire());

  space_patrol::Playfield field;
  field.new_run();
  field.set_joystick_device("");
  const double x0 = field.battle().starfield().mean_screen_x(800, 600);
  field.feed_joystick_axis(0, 32767);
  field.tick(0.20);
  CHECK(field.battle().starfield().mean_screen_x(800, 600) < x0);

  field.feed_joystick_axis(0, 0);
  field.tick(0.05);
  CHECK(!field.battle().fire_held());
  field.feed_joystick_button(0, true);
  field.tick(0.05);
  CHECK(field.battle().fire_held());
  CHECK(!field.battle().pulses().empty());
  field.feed_joystick_button(0, false);
  field.tick(0.05);
  CHECK(!field.battle().fire_held());

  return suite_test::done("joystick");
}
