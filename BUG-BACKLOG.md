# Bug backlog

Reviewed 2027-01-01 against the 1.0.0 sources, commit `c96bbad`.

`meson test` runs `m0-starfield`, `m1-chart`, `m2-fight`, `m3-campaign`, `m4-ramp`, `m5-finish`, `meet-group`, `hull-hud`, `dead-station`, `joystick`, `rules-dialog`, and `chart-labels`. Those tests passed. `./scripts/lint.sh` passed. The live window opened over Vale with a moving starfield, five raiders, SCORE and HIGH, the chart, warp, station dock, pause, shields, scanner, bomb sight, Rules, and About. The assertions below are defects against `DEVELOPMENT.md`. Chart cap 4, destroyer gate after 3 clears, and 30 frames a second stay tunable starts and are not listed as bugs.

## Open

None.

## Closed

### Vale and Pella labels overlap on the chart

- Severity: display
- Confidence: high
- Where: `src/playfield.cpp` `Playfield::paint_chart`
- Trigger: Open the chart while Pella is close to Vale on the Vale side of the label.
- Outcome: The moon label is drawn below Pella, and the Vale label is drawn above Vale. When the moon is under the planet the two names run together as `VALEPELLA`. Live chart shots showed that overlap.
- Fixed in 1.0.9: Vale and Pella labels sit on the side away from each other, and a label that would hit another body or name moves to a free side. `chart-labels` paints the chart with Pella above Vale and again with Pella below Vale, and checks that both names are drawn and the gap between the bodies stays clear.


### Rules Close covers the last visible line

- Severity: display
- Confidence: high
- Where: `src/rules_dialog.cpp` `RulesDialog::RulesDialog`
- Trigger: Help, Rules. Leave the dialog at its 460×360 default size.
- Outcome: The Close button sits on top of the last visible rules line. The text does scroll, so the rest of the rules can be reached. The covered line is hard to read.
- Fixed in 1.0.8: Close sits in the content area below the scrolled rules. `rules-dialog` checks that the button does not overlap the scroll.

### A joystick is not read

- Severity: missing
- Confidence: high
- Where: `src/main_window.cpp`, `src/playfield.cpp`, `src/main.cpp`
- Trigger: Plug in a joystick and try to steer or fire with it.
- Outcome: `DEVELOPMENT.md` says a joystick, when present, maps stick to steer and button to fire. The process reads keyboard only. Gamepad mapping beyond one stick and one button is parked. The one-stick, one-button mapping is not.
- Fixed in 1.0.7: The process reads `/dev/input/js0` when it is present. Stick axis 0 yaws, axis 1 speeds or climbs, and button 0 fires. `joystick` checks the deadzone, the axis map, fire, and a live playfield yaw and shot.

### A destroyed station is still drawn as a live harbour

- Severity: incorrect
- Confidence: high
- Where: `src/playfield.cpp` `Playfield::paint_chart`
- Trigger: Let a group destroy a station, then open the chart.
- Outcome: `paint_chart` draws every body and does not check `body.alive`. The dead station keeps its square and name. `warp_body` refuses a dead station, so the cursor cannot circle it and the `GONE` readout never appears. `DEVELOPMENT.md` says a destroyed station stays gone.
- Fixed in 1.0.6: A dead station is drawn as a hollow mark with an X. The cursor can circle it, the readout shows `GONE`, and warp still refuses it. `dead-station` checks the readout, the refused warp, and the chart paint.

### Hull has no readout

- Severity: incorrect
- Confidence: high
- Where: `src/playfield.cpp` `Playfield::paint_hud`
- Trigger: Turn shields off and take hits. Watch the HUD and the `T` systems line.
- Outcome: Shields-down hits remove 14 hull and can wreck a ship system. Hull 0 ends the run with `SHIP DESTROYED`. The HUD shows energy, weapon, heat, shields, and `TARGETS` or `SYS E W S R`. It never shows hull. The live cockpit and station views had no hull meter.
- Fixed in 1.0.5: The HUD draws a HULL meter from `world_.hull() / World::kMaxHull`. `hull-hud` paints the playfield and checks that the meter shrinks after hull damage.

### A warp to a transit group is dropped if the group arrives during the warp

- Severity: incorrect
- Confidence: high
- Where: `src/world.cpp` `World::arrive_at`, `World::warp_group`
- Trigger: Circle a group in transit and warp. Let that group reach its target during the 1.10 s warp.
- Outcome: `arrive_at` accepts the group only while `warp_group` is true, which requires `alive && !attacking`. If the group is already attacking, arrival clears `location_group_` and does not move the cutter. The warp cost is already spent. A forced case left the cutter at Vale with energy 94.
- Fixed in 1.0.4: `arrive_at` intercepts a live group even after it starts attacking. `m3-campaign` warps to the inbound Dune group placed close enough to arrive during the warp and checks that the cutter meets that group.

### A group that arrives while the cutter is already there does not start a fight

- Severity: incorrect
- Confidence: high
- Where: `src/playfield.cpp` `Playfield::start_fight`, `Playfield::tick`, `Playfield::arrive`
- Trigger: Warp to Dune, or stay over Vale, before the inbound group reaches that body. Wait until `World` marks the group attacking.
- Outcome: `start_fight` runs only from `reset` and `arrive`. `tick` never starts a fight when `group_here()` becomes non-null. After a forced arrival at Dune, `World` reported 3 raiders at Dune and `Battle` still had 0 raiders. `DEVELOPMENT.md` says to clear the current groups or meet them over a world.
- Fixed in 1.0.3: `Playfield::tick` starts the fight when a group is here and the battle is not already engaged. `meet-group` warps to Dune before the inbound group arrives and checks that the fight starts with those 3 raiders.

### Groups aimed at a world or moon never arrive

- Severity: incorrect
- Confidence: high
- Where: `src/world.cpp` `World::reset`, `World::tick_groups`, `World::spawn_next_group`
- Trigger: Start a run and watch the inbound group aimed at Dune. Leave any later group aimed at Nival, Dune, Vale, or Pella.
- Outcome: Group speed starts at 0.20 and rises by 0.03 per clear. Nival, Dune, and Vale move at about 0.25, 0.30, and 0.31 along their orbits. Pella is faster still. A chasing group stays behind the body and never closes to the 0.08 arrival distance. After 120 s the opening Dune group was still in transit, 1.36 units from Dune. Stations do not orbit, so a station-aimed group can arrive. The opening Vale group starts already attacking, so the first fight still happens. City loss from a saucer group left alone over a world does not start for a group that never arrives. Live chart shots showed the inbound lights still off Dune while the planets moved on.
- Fixed in 1.0.2: Group speed starts at 0.60, faster than Nival, Dune, Vale, and Pella. The opening Dune group arrives, and a saucer group aimed at Pella arrives and then takes a city. `m3-campaign` checks both arrivals.

### Destroying the command ship spawns another command ship

- Severity: incorrect
- Confidence: high
- Where: `src/battle.cpp` `Battle::advance_phase`
- Trigger: A campaign fight with `command` true. Kill every raider and saucer, then hit the command ship until its hull reaches 0.
- Outcome: The third hit sets `command_.alive` false, `command_.hull` 0, and counts a kill. The next `advance_phase` sees `wants_command_ && !command_.alive && command_.hull == 0` and calls `spawn_command()` again. The new ship has hull 3. `fight_cleared()` stays false, the group never clears, and the ramp never starts. A headless fight that landed three command-ship hits printed `kills=1`, then `alive=1 hull=3`.
- Fixed in 1.0.1: `advance_phase` spawns the command ship only when `wants_command_` is true and `command_seen_` is still false. A destroyed ship stays gone, `fight_cleared()` becomes true, and the message is `GROUP CLEAR`. `m4-ramp` kills the command ship and checks that it does not return.
