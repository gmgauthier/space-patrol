# Space Patrol development plan

A gtkmm-3 space-combat guest for LCOS. The play is the 1986 Atari XE game that shipped as Star Raiders II: a battle window, a system chart, warp, and a home system under attack.

Display name: **Space Patrol**  
Binary / repo / package: `space-patrol`  
APP_ID: `org.gmgauthier.SpacePatrol`  
License: The Unlicense (`UNLICENSE`)  
Intended repos: https://gitea.scriptorium/gmgauthier/space-patrol (origin), https://github.com/gmgauthier/space-patrol

## Status (2027-01-01)

**1.3.2.** Launch opens paused and shows `PRESS F2 TO PLAY`. The 1.3.1 command ship remains. The 1.3.0 animation remains. The 1.2.1 sounds remain. The 1.1.0 play-test fixes remain.

The rules below are the 1.0 game. Study the 1986 Atari 8-bit / XE game if a cockpit, chart, or fight-order rule is unclear, then write the rule here. That game’s names, ships, planets, sprites, and sounds stay with Atari. This guest uses original names and original drawings. Sound and the later drawings stay original too.

## 1. Locked decisions

| Decision | Choice |
|---|---|
| Product | Original guest. Play follows the 1986 XE cockpit-and-chart game |
| Name | Space Patrol. Binary `space-patrol` |
| Cockpit motion | Moving starfield. Forward, side-to-side, and up-down |
| Toolkit | C++17, gtkmm-3.0, GTK3 CSS, Meson (`warning_level=2`). From M6, GStreamer plays the original effects |
| Look | One decorated window. Cockpit and chart drawn by Cairo. Clearlooks-Phenix draws the menus and dialogs. The window manager draws the title bar |
| Views | Battle window and system chart. Space switches them |
| Campaign | One home star system. Continuous ramp. No second star system in 1.0 |
| Groups | Invader groups move on the chart. Each group ends with a Command Ship |
| Destroyers | Join later groups. Early groups are fighters, then the Command Ship |
| Stations | Three refuel stations. The count stays three for the whole run |
| Lose | Energy empty, ship destroyed, every city gone, or every station gone |
| End | Endless run. Score and rank are the result |
| Star recharge | Parked |
| Files | No saved game. Config `~/.config/space-patrol/space-patrol.ini` |
| Init | No systemd |
| Network | None |
| License | The Unlicense |
| Versioning | Semantic (`MAJOR.MINOR.PATCH`). `meson.build` is the source of truth. The Debian changelog and git tag `vX.Y.Z` match it. `0.1.0` is M0. Later milestones ship as the next `0.x`. Completing the 1.0 plan is `1.0.0`. After that, a compatible feature is the next minor. M6 is `1.2.0`. M7 is `1.3.0` |

## 2. Place in the suite

Space Patrol is a guest beside Kablamo! and Alaska. Each game is its own repository.

The ISO already includes Maelstrom, AisleRiot, Micropolis, and Zork. Maelstrom is a space shooter of another kind. Space Patrol is the cockpit, the chart, and the home-system defence.

Kablamo! is Minesweeper. Alaska is Klondike. Space Patrol does not absorb either.

Sideboard learns a guest from the GitHub topic `lcos-guest`, `sideboard.ini` (`display=Space Patrol`), and a release `.deb`. The 1.0.0 release is published. The mark is on the default branch.

## 3. House rules

- Devuan Excalibur / LCOS, XLibre, XFCE, Clearlooks-Phenix
- No systemd, no PackageKit, no custom title bar, no daemon, no online account, no AI
- Local ini only
- Borrow the LCOS palette for chrome. The cockpit and chart are original drawings
- Do not use Bryan’s seal
- Do not copy Atari names, sprites, planet art, or sounds
- Ship `.deb`, source tarball, and AppImage from `0.1.0` onward
- Tests headless and offline. Lint covers `src/` only

## 4. Names in the game

Working names, original to this guest:

| Role | Working name |
|---|---|
| Home star | Helios |
| Ice planet | Nival |
| Desert planet | Dune |
| Garden planet | Vale |
| Moon of Vale | Pella |
| Player ship | the cutter |
| Small attackers | raiders |
| City attackers | saucers |
| Group closer | command ship |
| Harbours | stations |

The garden planet is the start world. The cutter begins in orbit over Vale while the first raider group is already in the battle window.

## 5. Play

### 5.1 Start

Launch opens paused in the battle window over Vale and shows `PRESS F2 TO PLAY`. The fight, chart, and starfield stay frozen until F2 or Game, New. A new run then opens in the battle window over Vale. Score is 0. Energy is full. Shields start on. Three stations sit outside the outer planet orbit. The first group is raiders, then a command ship.

### 5.2 Battle window

The cutter is locked in orbit over the current world, or in open space when the warp target was a group or a station.

- Left and right steer
- Over a world, forward speeds up and back brakes
- In open space, forward and back move up and down
- The battle window carries a moving starfield. Stars stream toward the viewer as the cutter flies forward, slide sideways when the cutter yaws, and slide vertically when the cutter climbs or dives. Over a world, speed changes the forward rush. In open space, climb and dive move the field up and down. A stopped cutter still drifts slowly. Pause freezes the field with the rest of the fight
- Fire shoots, or warps when the chart is up and a destination is circled
- Raiders fall to the pulse lasers
- After the raiders, saucers attack if that group carries them. The ship computer selects the ion cannon
- Pulse lasers cannot hit a shielded saucer. The ion cannon can. Saucers also drop their shields while they fire
- A saucer takes two hits. The first hit leaves a crack on the hull. The second hit destroys it
- After the last saucer, or after the last raider when the group has no saucers, the command ship appears. The command ship takes three hits
- Holding fire too long overheats the lasers and they misfire
- `S` toggles shields. Shields drain energy
- `T` switches the tactical scanner between targets and ship systems
- `P` pauses and resumes
- `W` is bound. Bombing and the second star system are parked, so `W` shows the bomb sight and has no bases to hit in 1.0
- From M6, `M` toggles mute. Mute is remembered in the ini

From M6, the battle window plays original effects: engine noise that follows speed, pulse and ion fire, a misfire click, an enemy-destroyed burst, a hull-hit explosion, a repeating alarm for low energy or low hull, a warp swoosh, and one game-over sound. Pause, lose, and mute silence the engine.

From M7, each world keeps its 1.1 horizon colour and gains 8-bit bands and shade patches. At a live station the starfield shows an original station large enough to read as a harbour. Enemy bolts are brighter, rounder shots, with a short muzzle burst when they leave the cannon. Raiders keep the diamond hull and gain small vertical wings. Saucers are a slightly wider disc with tapered ends and a small dome. The command ship is a slightly wider purple spar with I-beam ends and a blinking lamp on top. A shield hit flashes the screen cyan. A hull hit flashes it red. The hull-hit explosion still plays only when the shields are down.

### 5.3 System chart

Space opens the chart. The star sits in the centre. Nival, Dune, Vale, and Pella ride their orbits. Three stations sit outside the outer orbit. Invader groups appear as clusters of lights and move toward a world or a station.

Steer a dotted trajectory line. When the line reaches a destination, a circle marks it and the readout shows the world, its cities, and the raiders and saucers there. Fire warps. Space returns to the battle window.

The cutter can warp to:

- a home world or the moon, to fight over its cities
- a group in transit
- a station, to dock, refuel, and repair

Chart time keeps running while the battle window is up. A group that reaches a world starts attacking it. A saucer group left alone over a world destroys cities. A group that reaches a station can destroy that station.

### 5.4 Groups and the ramp

A group is one fight: raiders, then saucers if that group carries them, then the command ship. Leaving a fight keeps the remaining raiders, saucers, and command-ship hull. A group that empties a world's cities retargets. A station kill spawns a replacement group.

The run is a continuous loop:

1. Clear the current groups, or meet them over a world
2. The next groups spawn from the rim of the chart
3. Group speed steps up after each clear
4. After a few clears, the chart holds one more group at a time, up to a readable cap
5. After the destroyer gate, new groups include saucers
6. Every group still ends with a command ship

The station count stays three. Difficulty does not remove a station. A destroyed station stays gone.

Working numbers, tunable in play:

| Knob | 1.0 start |
|---|---|
| Stations | 3, fixed |
| Chart group cap | 4 |
| Destroyer gate | after 3 groups cleared |
| Speed step | a small increase per group cleared |
| Cities | spread across Nival, Dune, Vale, and Pella |

### 5.5 Energy, damage, stations

Energy drains from shields, from warp, and from hits that get through. Energy at zero ends the run.

Hits can damage shields, engines, weapons, the scanner, or the radio. Damaged engines make the cutter move badly. A damaged scanner makes a fight harder. A damaged radio hides groups on the chart. Cockpit messages stay. Energy at or below 20 shows `ENERGY LOW`. From M6, that same gate starts the alarm. From 1.2.1, hull at or below 20 starts the same alarm. A hit that lowers the hull plays an explosion. The alarm stops when both energy and hull recover, on dock repair, on lose, on pause, and on mute.

A station docks automatically, refuels, and repairs. Stations are the only harbour. Direct star recharge is parked.

### 5.6 Lose and score

The run ends when any one of these is true:

- energy is empty
- the cutter is destroyed
- every city is gone
- every station is gone

There is no campaign win. The score and rank stay on screen. From M6, the game-over sound plays once when the run ends.

Working points, from the 1986 table with original names:

| Target | Points |
|---|---|
| Raider | 100 |
| Saucer | 500 |
| Command ship | 5000 |
| City saved, at the end of a run | 2000 each |

Ranks use the 1986 score bands, from the lowest rank through the top rank at 240,000.

## 6. Window

The title is `Space Patrol`. The first launch is a cockpit-sized window, and it is not maximized. The window remembers its size and position.

```
+------------------------------------------------------------------+
| Game   Help                                                      |
+------------------------------------------------------------------+
| SCORE 000000          MESSAGE WINDOW           HIGH 000000       |
|                                                                  |
|                     [ battle window ]                            |
|                     moving starfield                             |
|                     planet horizon                               |
|                     station, when docked                         |
|                                                                  |
| energy   hull   weapons   scanner   ship systems                 |
+------------------------------------------------------------------+
```

Space replaces the battle window with the chart, the trajectory line, and the readout. Menus, the status line, and the dialogs are GTK. The playfield is one `Gtk::DrawingArea`.

### Menus

**Game.** **Help.** Mnemonics: **G**ame, **H**elp.

| Item | What it does |
|---|---|
| New | Start a fresh run |
| Pause | Same as `P` |
| Mute | Same as `M`, from M6 |
| Exit | Close the window |
| Rules | The sentences in section 5 |
| About Space Patrol | Name, version, one sentence, the Unlicense, Close |

### Keys

| Key | Action |
|---|---|
| Arrows | Stick: steer, speed, or climb |
| Left Ctrl | Fire, or warp from the chart |
| Space | Battle window or chart |
| `P` | Pause. On the launch screen, P waits for F2 |
| `S` | Shields |
| `T` | Scanner mode |
| `W` | Space weapons or bomb sight, in the battle window |
| `M` | Mute, from M6 |
| F2 | Start from the launch screen, otherwise a new run |

A joystick, when present, maps the same way: stick to steer, button to fire. Left Ctrl is fire so Space can stay the chart key, matching the 1986 split between the space bar and the stick button.

## 7. Config

```
[space-patrol]
width=
height=
x=
y=
high_score=0
muted=0
```

A missing file is the defaults. A broken value falls back per key. Size counts only when both width and height are usable. Position counts only when both `x` and `y` are present. `high_score` is the best finished run. From M6, `muted` is `0` or `1`. A missing or broken `muted` is unmuted.

## 8. Architecture

The split is the same as Alaska: a headless model, and a Cairo view.

`World` holds the star, the four worlds, city counts, the three stations, the live groups, the cutter’s energy, damage, score, and the ramp counters. It knows nothing about GTK. Chart motion, city loss, station loss, warp arrival, docking, and lose checks are functions on `World`. Tests drive `World` directly.

`Battle` holds the current fight: cutter pose, speed, climb, raiders, saucers, the command ship, shots, laser heat, the planet horizon, and the starfield. It is also headless. Each star is a point in a shallow volume in front of the cutter. Forward motion pulls stars toward the camera and recycles a star that passes the near plane. Yaw slides the field sideways. Climb and dive slide it vertically. A fight starts when `World` warps the cutter to a group or a world that has enemies. A cleared fight reports kills and remaining city damage back to `World`.

`Cockpit` and `Chart` are paint and hit-test on one `Gtk::DrawingArea`. They read `World` and `Battle`. The cockpit paints the starfield first, then the planet, then ships and shots. They are not a widget per star or blip.

From M6, `Sound` owns GStreamer. It tries Pulse, then ALSA, matching EarBlaster and Needle. `World` and `Battle` stay headless and only raise events. Effects are generated in process. There are no 1986 sample files. If the sink fails to open, the game keeps running silent.

The game loop is a GLib timeout, target 30 frames a second. Pause stops `World` and `Battle` and leaves the last frame on screen. Chart time and battle time use the same tick, so a fight over Vale does not freeze a group moving toward Dune.

Warp is a short timed state: energy cost, then arrival in orbit or in open space. Docking is a timed state at a live station.

Drawings are Cairo paths in the source tree. There is no Atari bitmap, and no 3D engine in 1.0. The 1986 game is a cockpit, a scanner, a chart, and scaled sprites over a planet. Cairo can draw that.

Theme: if `GTK_THEME` is already set, leave it. Otherwise Clearlooks-Phenix, then Clearlooks, then Adwaita:light. Force the X11 backend when `GDK_BACKEND` is unset, the same way Alaska and Kablamo! do.

Single-instance lock: `$XDG_RUNTIME_DIR/space-patrol.lock`.

### Source layout, when M0 starts

| Path | Role |
|---|---|
| `src/world.*` | Chart, cities, stations, groups, energy, lose |
| `src/battle.*` | Cockpit fight and starfield motion |
| `src/starfield.*` | Star positions, recycle, and projection, if `Battle` grows too large |
| `src/playfield.*` | DrawingArea, cockpit paint, chart paint |
| `src/sound.*` | GStreamer playback of the original effects, from M6 |
| `src/main_window.*` | Menus, keys, loop, ini |
| `tests/` | Headless `World` and `Battle` checks. From M6, sound events use `fakesink` |

## 9. Milestones

### M0 — Window

Shipped as `0.1.0`. Meson, `scripts/lint.sh`, the desktop file, the cockpit chrome, the battle window with a moving starfield, Space to the empty chart, Game and Help, About, and Rules. Over Vale, arrows yaw and change speed. Climb is in the starfield and covered by the headless test. The loop draws. Fire does nothing to a run yet. Packaging files, `INSTALL.md`, the `.deb`, the tarball, and the AppImage ship with this release.

### M1 — Chart and warp

Shipped as `0.2.0`. `World` places Helios, the four worlds, and three stations. The chart cursor steers a dotted trajectory. A circle marks a destination. Left Ctrl warps, then the cutter arrives in orbit or in open space. Headless tests cover a warp to Vale, a warp to a station, and a refused warp with no destination circled.

### M2 — First fight

Shipped as `0.3.0`. The opening Vale fight: raiders, pulse lasers, heat, steering, speed, and the starfield tied to that motion. Clear the raiders. Headless tests cover a hit, a miss, overheat, a cleared raider pack, and star recycle after forward flight. The command ship, saucers, chart groups, city loss, docking, lose checks, and score stay later.

### M3 — Campaign pressure

Shipped as `0.4.0`. Groups move on the chart. Cities fall when a saucer group is left alone. Stations can be destroyed. Energy, shields, docking, and the four lose checks. Headless tests cover each lose condition, a dock repair, and a city hit while the cutter is elsewhere. The command ship, the destroyer gate, the ramp, score, and rank stay later.

### M4 — Ramp and closers

Shipped as `0.5.0`. Command ship ends every group. Saucers join after the destroyer gate. Speed and group count ramp to the cap. Score and rank. High score in the ini.

### M5 — 1.0

Shipped as `1.0.0`. The completed plan. Chart, warp, fights, campaign pressure, the ramp, score, and rank. README already carries **Vended by Grok Build**. Tag `v1.0.0`. Sideboard discovery follows that release. `1.0.1` keeps a destroyed command ship gone so the group can clear. `1.0.2` lets invader groups catch orbiting worlds and the moon. `1.0.3` starts the fight when a group arrives at the cutter's current world. `1.0.4` keeps a warp to a transit group even if that group arrives during the warp. `1.0.5` shows hull on the HUD. `1.0.6` keeps a destroyed station gone on the chart. `1.0.7` reads a joystick stick and fire button. `1.0.8` keeps Rules Close below the last visible line. `1.0.9` keeps the Vale and Pella chart labels apart. `1.1.0` is the play-test pass: campaign sync, fight persistence, ion shields, radio messages, and the cockpit and chart drawings.

### M6 — Sound

Shipped as `1.2.0`. Five original effects, generated in process. No sample files from the 1986 game. `1.2.1` adds a hull-hit explosion, uses the same alarm for low hull, and plays a warp swoosh.

- Ambient engine noise. Pitch and loudness follow cutter speed. Pause, lose, and mute silence it. The chart keeps a quieter idle drone.
- Cannon fire. Pulse and ion are distinct. A misfire is a dull click.
- Enemy destroyed. One original burst when a raider, saucer, or command ship dies.
- Hull hit. An explosion plays when an enemy laser lowers the hull. A shield hit stays silent. The screen still flashes on both kinds of hit.
- Alarm. Repeats while energy or hull is at or below 20 and the run is still live. Stops when both recover, on dock repair, on lose, on pause, and on mute.
- Warp. A rising swoosh plays once when a chart warp starts.
- Game over. Plays once when the run ends.

`M` toggles mute. The Game menu gets Mute. Config gains `muted=0`. A missing or broken value is unmuted.

`Sound` owns GStreamer and tries Pulse, then ALSA. `Battle` and `World` stay headless and only raise events. If the sink fails to open, the game keeps running silent.

Headless tests cover event mapping, mute, pause silence, the energy and hull alarm gates, hull-hit and warp cues, and one-shot game over, using `fakesink`. Live check: hear engine, fire, kill, hull hit, alarm, warp, and lose, then mute.

Packaging: `libgstreamer1.0-dev`, `libgstreamer-plugins-base1.0-dev`, runtime `gstreamer1.0-plugins-base`, `gstreamer1.0-plugins-good`, Recommends `gstreamer1.0-pulseaudio | gstreamer1.0-alsa`. The AppImage bundles those plugins.

### M7 — Animation and graphics

Shipped as `1.3.0`. `1.3.1` draws the command ship as a slightly wider purple spar with I-beam ends and a blinking lamp. `1.3.2` opens paused and shows `PRESS F2 TO PLAY` until F2 or Game, New.

- Planet texture. Keep the 1.1 horizon colours. Add 8-bit bands and shade patches on Nival ice, Dune desert, Vale garden, and Pella rock. Chart bodies get the same limited palette so the worlds stay distinct.
- Station starfield. The 1.1 harbour box at the bottom of the battle window is too small. At a live station, draw an original station in the starfield: hull, docking ring, and lights, large enough to read as a harbour. A destroyed station stays empty space.
- Enemy lasers. Bolts are thin red strokes in 1.1. Make them brighter, rounder shots, with a short muzzle burst when they leave a raider, saucer, or command ship. Cutter pulse and ion shots stay as they are.
- Hit flash. An enemy shot that hits the shields flashes the screen cyan. A shot that hits the hull with the shields down flashes it red. The hull-hit explosion still plays only for the hull hit.
- Saucers. Draw a slightly wider disc with tapered ends and a small dome, so the ship reads as a saucer.
- Raiders. Keep the diamond hull and add small vertical wings on each side.
- Command ship. Draw a slightly wider purple spar with I-beam ends and a blinking lamp on top.

Headless paint tests check horizon shade pixels, station pixels at a live harbour, bolt size or colour, the shield and hull flash pixels, raider wing pixels, and the command-ship I-beam and lamp pixels. Live check: Vale, Dune, a station, an enemy volley, a shield flash, a hull flash, a saucer, a winged raider, and a command ship.

## 10. Parked

- Direct star recharge
- The second star system, bombing runs, and attack bases
- Difficulty levels that remove stations
- A campaign win
- A saved half-played run
- Gamepad mapping beyond one stick and one button

## 11. Traps

- A widget per star, planet, or enemy
- A still starfield in the battle window
- Star motion that ignores yaw, speed, or climb
- Copying Atari sprites, planet names, ship names, planet art, or the 1986 sounds
- A modern 3D engine for a cockpit-and-chart game
- Space as both the chart key and the fire key
- Freezing chart time during a battle
- Letting the station count drop because the ramp rose
- Ending a group without the command ship, once M4 is in
- A custom title bar
- Setting `GTK_THEME` when it is already set
- Bryan’s seal on the window icon or About
