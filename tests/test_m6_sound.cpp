/* SPDX-License-Identifier: Unlicense */

#include "battle.hpp"
#include "playfield.hpp"
#include "settings.hpp"
#include "sound.hpp"
#include "world.hpp"
#include "check.hpp"

#include <gdk/gdkkeysyms.h>
#include <glib.h>
#include <gtkmm.h>

#include <string>

namespace {

class MuteField : public space_patrol::Playfield {
 public:
  void press_m()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_m;
    on_key_press_event(&key);
  }

  void press_ctrl()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_Control_L;
    on_key_press_event(&key);
  }

  void press_space()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_space;
    on_key_press_event(&key);
  }

  void press_s()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_PRESS;
    key.keyval = GDK_KEY_s;
    on_key_press_event(&key);
  }

  void release_ctrl()
  {
    GdkEventKey key{};
    key.type = GDK_KEY_RELEASE;
    key.keyval = GDK_KEY_Control_L;
    on_key_release_event(&key);
  }
};

bool heard_has(const space_patrol::Sound& sound, space_patrol::Cue cue)
{
  for (space_patrol::Cue item : sound.heard()) {
    if (item == cue)
      return true;
  }
  return false;
}

int heard_count(const space_patrol::Sound& sound, space_patrol::Cue cue)
{
  int n = 0;
  for (space_patrol::Cue item : sound.heard()) {
    if (item == cue)
      ++n;
  }
  return n;
}

}  // namespace

int main(int argc, char** argv)
{
  Gtk::Main kit(argc, argv);
  g_setenv("SPACE_PATROL_AUDIO_SINK", "fakesink", TRUE);

  CHECK(space_patrol::alarm_wanted(20.0, 100.0, false, false, false));
  CHECK(space_patrol::alarm_wanted(8.0, 100.0, false, false, false));
  CHECK(space_patrol::alarm_wanted(100.0, 20.0, false, false, false));
  CHECK(space_patrol::alarm_wanted(100.0, 8.0, false, false, false));
  CHECK(!space_patrol::alarm_wanted(21.0, 21.0, false, false, false));
  CHECK(!space_patrol::alarm_wanted(12.0, 100.0, true, false, false));
  CHECK(!space_patrol::alarm_wanted(12.0, 100.0, false, true, false));
  CHECK(!space_patrol::alarm_wanted(12.0, 100.0, false, false, true));
  CHECK(!space_patrol::alarm_wanted(0.0, 100.0, false, false, false));
  CHECK(!space_patrol::alarm_wanted(100.0, 0.0, false, false, false));

  space_patrol::Battle battle;
  battle.reset(2);
  battle.note_fire();
  CHECK(battle.take_pulse_cues() == 1);
  CHECK(battle.take_ion_cues() == 0);
  CHECK(battle.take_misfire_cues() == 0);
  battle.set_fire_held(true);
  for (int i = 0; i < 50 && !battle.overheated(); ++i)
    battle.tick(0.05);
  CHECK(battle.overheated());
  for (int i = 0; i < 8; ++i)
    battle.tick(0.05);
  CHECK(battle.take_misfire_cues() >= 1);
  battle.set_fire_held(false);

  battle.reset(3);
  battle.begin_fight(1, 0, false);
  battle.clear_raiders();
  battle.add_raider(0.0, 0.0, 2.4);
  battle.note_fire();
  for (int i = 0; i < 40 && battle.hits() == 0; ++i)
    battle.tick(0.05);
  CHECK(battle.hits() == 1);
  CHECK(battle.take_destroy_cues() == 1);
  CHECK(battle.take_raider_kills() == 1);

  battle.reset(4);
  battle.begin_fight(0, 1, false);
  CHECK(battle.ion_cannon());
  battle.note_fire();
  CHECK(battle.take_ion_cues() == 1);
  CHECK(battle.take_pulse_cues() == 0);

  space_patrol::Sound sound;
  CHECK(sound.open());
  CHECK(sound.ready());
  sound.set_engine(true, 1.15, false);
  CHECK(sound.engine_on());
  sound.set_engine(true, 1.15, true);
  CHECK(sound.engine_on());
  sound.set_engine(false, 1.15, false);
  CHECK(!sound.engine_on());
  sound.play(space_patrol::Cue::Pulse);
  sound.play(space_patrol::Cue::Ion);
  sound.play(space_patrol::Cue::Misfire);
  sound.play(space_patrol::Cue::Destroyed);
  sound.play(space_patrol::Cue::Hit);
  sound.play(space_patrol::Cue::Warp);
  sound.play(space_patrol::Cue::GameOver);
  CHECK(heard_has(sound, space_patrol::Cue::Pulse));
  CHECK(heard_has(sound, space_patrol::Cue::Ion));
  CHECK(heard_has(sound, space_patrol::Cue::Misfire));
  CHECK(heard_has(sound, space_patrol::Cue::Destroyed));
  CHECK(heard_has(sound, space_patrol::Cue::Hit));
  CHECK(heard_has(sound, space_patrol::Cue::Warp));
  CHECK(heard_has(sound, space_patrol::Cue::GameOver));
  sound.set_alarm(true);
  CHECK(sound.alarm_on());
  CHECK(heard_count(sound, space_patrol::Cue::Alarm) == 1);
  sound.set_alarm(true);
  CHECK(heard_count(sound, space_patrol::Cue::Alarm) == 1);
  sound.set_muted(true);
  CHECK(sound.muted());
  CHECK(!sound.engine_on());
  CHECK(!sound.alarm_on());
  sound.clear_heard();
  sound.play(space_patrol::Cue::Pulse);
  sound.set_alarm(true);
  CHECK(sound.heard().empty());
  sound.set_muted(false);
  sound.close();

  MuteField field;
  field.new_run();
  CHECK(!field.sound().ready());
  field.tick(0.03);
  CHECK(!field.sound().ready());
  CHECK(field.enable_sound());
  field.tick(0.03);
  CHECK(field.sound().engine_on());
  field.sound().clear_heard();
  field.press_ctrl();
  field.release_ctrl();
  field.tick(0.03);
  CHECK(heard_has(field.sound(), space_patrol::Cue::Pulse));
  field.toggle_pause();
  field.tick(0.03);
  CHECK(!field.sound().engine_on());
  CHECK(!field.sound().alarm_on());
  field.toggle_pause();
  field.world().set_energy(16.0);
  field.tick(0.03);
  CHECK(field.sound().alarm_on());
  CHECK(heard_has(field.sound(), space_patrol::Cue::Alarm));
  field.world().set_energy(100.0);
  field.tick(0.03);
  CHECK(!field.sound().alarm_on());
  field.world().set_hull(16.0);
  field.sound().clear_heard();
  field.tick(0.03);
  CHECK(field.sound().alarm_on());
  CHECK(heard_has(field.sound(), space_patrol::Cue::Alarm));
  field.world().set_hull(100.0);
  field.tick(0.03);
  CHECK(!field.sound().alarm_on());
  field.press_s();
  CHECK(!field.battle().shields());
  field.sound().clear_heard();
  const double hull_before = field.world().hull();
  for (int i = 0; i < 240 && field.world().hull() >= hull_before; ++i)
    field.tick(0.03);
  CHECK(field.world().hull() < hull_before);
  CHECK(heard_has(field.sound(), space_patrol::Cue::Hit));
  field.press_s();
  CHECK(field.battle().shields());
  field.world().set_hull(100.0);
  field.sound().clear_heard();
  bool shield_hit = false;
  double energy_prev = field.world().energy();
  for (int i = 0; i < 240 && !shield_hit; ++i) {
    field.tick(0.03);
    if (energy_prev - field.world().energy() >= 3.0)
      shield_hit = true;
    energy_prev = field.world().energy();
  }
  CHECK(shield_hit);
  CHECK(field.world().hull() == 100.0);
  CHECK(!heard_has(field.sound(), space_patrol::Cue::Hit));
  field.press_space();
  field.tick(0.03);
  field.sound().clear_heard();
  field.press_ctrl();
  field.release_ctrl();
  CHECK(field.world().warping());
  field.tick(0.03);
  CHECK(heard_count(field.sound(), space_patrol::Cue::Warp) == 1);
  field.tick(0.03);
  CHECK(heard_count(field.sound(), space_patrol::Cue::Warp) == 1);
  field.press_m();
  CHECK(field.muted());
  field.tick(0.03);
  CHECK(!field.sound().engine_on());
  CHECK(!field.sound().alarm_on());
  field.sound().clear_heard();
  field.press_ctrl();
  field.release_ctrl();
  field.tick(0.03);
  CHECK(field.sound().heard().empty());
  field.press_m();
  CHECK(!field.muted());
  field.world().set_energy(0.0);
  field.tick(0.03);
  CHECK(field.world().lost() == space_patrol::Lose::Energy);
  field.tick(0.03);
  CHECK(heard_count(field.sound(), space_patrol::Cue::GameOver) == 1);
  field.tick(0.03);
  CHECK(heard_count(field.sound(), space_patrol::Cue::GameOver) == 1);
  CHECK(!field.sound().engine_on());

  gchar* dir = g_dir_make_tmp("space-patrol-m6-XXXXXX", nullptr);
  CHECK(dir != nullptr);
  const std::string path = std::string(dir) + "/space-patrol.ini";
  space_patrol::Settings settings;
  settings.muted = true;
  settings.save(path);
  space_patrol::Settings loaded;
  loaded.load(path);
  CHECK(loaded.muted);
  g_file_set_contents(path.c_str(), "[space-patrol]\nmuted=maybe\n", -1, nullptr);
  loaded.load(path);
  CHECK(!loaded.muted);
  g_free(dir);

  return suite_test::done("m6-sound");
}
