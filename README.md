# Space Patrol

**Vended by Grok Build**

![Space Patrol battle window over Vale](brand/screenshot-cockpit.png)

A space-combat guest for The Lunduke Computer Operating System (LCOS). The play is the 1986 Atari XE cockpit-and-chart game: defend a home star system, warp from the system chart, and fight from the battle window.

Display name: **Space Patrol**. Binary: `space-patrol`. Unlicense.

LCOS itself: [https://github.com/BryanLunduke/LCOS](https://github.com/BryanLunduke/LCOS)

![Space Patrol system chart](brand/screenshot-chart.png)

## Status

**1.0.9.** The completed plan, plus patches that keep a destroyed command ship gone, let invader groups catch orbiting worlds and the moon, start the fight when a group arrives at the cutter's current world, keep a warp to a transit group even if that group arrives during the warp, show hull on the HUD, keep a destroyed station gone on the chart, read a joystick stick and fire button, keep Rules Close below the last visible line, and keep the Vale and Pella chart labels apart. The plan of record is [DEVELOPMENT.md](DEVELOPMENT.md).

| Doc | What |
|---|---|
| [DEVELOPMENT.md](DEVELOPMENT.md) | Locked play, lose conditions, architecture, and milestones |
| [INSTALL.md](INSTALL.md) | `.deb`, tarball, AppImage, and a git build |

## Build

```
sudo apt install build-essential meson ninja-build pkg-config g++ libgtkmm-3.0-dev clang-format cppcheck
meson setup build
meson compile -C build
meson test -C build
./build/space-patrol
```

## License

[The Unlicense](https://unlicense.org). See [UNLICENSE](UNLICENSE).
