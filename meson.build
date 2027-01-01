project(
  'space-patrol',
  'cpp',
  version: '1.3.2',
  license: 'Unlicense',
  meson_version: '>=0.56',
  default_options: [
    'cpp_std=c++17',
    'warning_level=2',
    'prefix=/usr',
  ],
)

gtkmm = dependency('gtkmm-3.0')
gst = dependency('gstreamer-1.0')
gst_app = dependency('gstreamer-app-1.0')
gst_deps = [gtkmm, gst, gst_app]

conf = configuration_data()
conf.set_quoted('VERSION', meson.project_version())
conf.set_quoted('APP_ID', 'org.gmgauthier.SpacePatrol')
conf.set_quoted('DATADIR', get_option('prefix') / get_option('datadir') / 'space-patrol')
conf.set_quoted('SOURCE_ROOT', meson.project_source_root())

configure_file(
  output: 'config.hpp',
  configuration: conf,
)

inc = include_directories('.', 'src')

executable(
  'space-patrol',
  'src/main.cpp',
  'src/application.cpp',
  'src/paths.cpp',
  'src/main_window.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/settings.cpp',
  'src/sound.cpp',
  'src/about_dialog.cpp',
  'src/rules_dialog.cpp',
  include_directories: inc,
  dependencies: gst_deps,
  install: true,
  install_dir: get_option('bindir'),
)

m0_starfield = executable(
  'space-patrol-m0-starfield',
  'tests/test_m0_starfield.cpp',
  'src/starfield.cpp',
  'src/battle.cpp',
  include_directories: inc,
)
test('m0-starfield', m0_starfield)

m1_chart = executable(
  'space-patrol-m1-chart',
  'tests/test_m1_chart.cpp',
  'src/world.cpp',
  include_directories: inc,
)
test('m1-chart', m1_chart)

m2_fight = executable(
  'space-patrol-m2-fight',
  'tests/test_m2_fight.cpp',
  'src/starfield.cpp',
  'src/battle.cpp',
  include_directories: inc,
)
test('m2-fight', m2_fight)

m3_campaign = executable(
  'space-patrol-m3-campaign',
  'tests/test_m3_campaign.cpp',
  'src/world.cpp',
  include_directories: inc,
)
test('m3-campaign', m3_campaign)

m4_ramp = executable(
  'space-patrol-m4-ramp',
  'tests/test_m4_ramp.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/settings.cpp',
  include_directories: inc,
  dependencies: [gtkmm],
)
test('m4-ramp', m4_ramp)

m5_finish = executable(
  'space-patrol-m5-finish',
  'tests/test_m5_finish.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/settings.cpp',
  include_directories: inc,
  dependencies: [gtkmm],
)
test('m5-finish', m5_finish)

meet_group = executable(
  'space-patrol-meet-group',
  'tests/test_meet_group.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('meet-group', meet_group)

hull_hud = executable(
  'space-patrol-hull-hud',
  'tests/test_hull_hud.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('hull-hud', hull_hud)

dead_station = executable(
  'space-patrol-dead-station',
  'tests/test_dead_station.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('dead-station', dead_station)

joystick = executable(
  'space-patrol-joystick',
  'tests/test_joystick.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('joystick', joystick)

rules_dialog = executable(
  'space-patrol-rules-dialog',
  'tests/test_rules_dialog.cpp',
  'src/rules_dialog.cpp',
  include_directories: inc,
  dependencies: [gtkmm],
)
test('rules-dialog', rules_dialog)

chart_labels = executable(
  'space-patrol-chart-labels',
  'tests/test_chart_labels.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('chart-labels', chart_labels)

playtest = executable(
  'space-patrol-playtest',
  'tests/test_playtest.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('playtest', playtest)

m6_sound = executable(
  'space-patrol-m6-sound',
  'tests/test_m6_sound.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  'src/settings.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('m6-sound', m6_sound, env: ['SPACE_PATROL_AUDIO_SINK=fakesink'])

m7_anim = executable(
  'space-patrol-m7-anim',
  'tests/test_m7_anim.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('m7-anim', m7_anim, env: ['SPACE_PATROL_AUDIO_SINK=fakesink'])

start_pause = executable(
  'space-patrol-start-pause',
  'tests/test_start_pause.cpp',
  'src/playfield.cpp',
  'src/world.cpp',
  'src/battle.cpp',
  'src/starfield.cpp',
  'src/joystick.cpp',
  'src/sound.cpp',
  include_directories: inc,
  dependencies: gst_deps,
)
test('start-pause', start_pause)

install_data(
  'data/space-patrol.desktop',
  install_dir: get_option('datadir') / 'applications',
)

install_data(
  'data/skin/lcos/lcos.css',
  install_dir: get_option('datadir') / 'space-patrol' / 'skin' / 'lcos',
)

install_data(
  'brand/icon.svg',
  rename: 'space-patrol.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps',
)
