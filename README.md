# Space Patrol

**Vended by Grok Build**

![Space Patrol battle window over Vale](brand/screenshot-cockpit.png)

A space-combat guest for The Lunduke Computer Operating System (LCOS). The play is the 1986 Atari XE cockpit-and-chart game: defend a home star system, warp from the system chart, and fight from the battle window.

Display name: **Space Patrol**. Binary: `space-patrol`. Unlicense.

LCOS itself: [https://github.com/BryanLunduke/LCOS](https://github.com/BryanLunduke/LCOS)

![Space Patrol system chart](brand/screenshot-chart.png)

## Status

**1.2.1.** Hull hits play an explosion, low hull reuses the energy alarm, and warp plays a rising swoosh. The 1.2.0 sounds remain. Planned next: M7 Animation as `1.3.0`. The plan of record is [DEVELOPMENT.md](DEVELOPMENT.md).

| Doc | What |
|---|---|
| [DEVELOPMENT.md](DEVELOPMENT.md) | Locked play, lose conditions, architecture, and milestones |
| [INSTALL.md](INSTALL.md) | `.deb`, tarball, AppImage, and a git build |

## Build

```
sudo apt install build-essential meson ninja-build pkg-config g++ libgtkmm-3.0-dev libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev clang-format cppcheck
meson setup build
meson compile -C build
meson test -C build
./build/space-patrol
```

## License

[The Unlicense](https://unlicense.org). See [UNLICENSE](UNLICENSE).
