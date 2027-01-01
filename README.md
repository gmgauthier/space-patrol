# Space Patrol

**Vended by Grok Build**

![Space Patrol battle window over Vale](brand/screenshot-cockpit.png)

A space-combat guest for The Lunduke Computer Operating System (LCOS). The play is the 1986 Atari XE cockpit-and-chart game: defend a home star system, warp from the system chart, and fight from the battle window.

Display name: **Space Patrol**. Binary: `space-patrol`. Unlicense.

LCOS itself: [https://github.com/BryanLunduke/LCOS](https://github.com/BryanLunduke/LCOS)

![Space Patrol system chart](brand/screenshot-chart.png)

## Status

**1.1.0.** The completed plan, plus play-test fixes: warp no longer clears the next group for free, a fight keeps remaining ships and command-ship hull, station kills spawn a replacement group, emptied worlds retarget, the ion cannon hits shielded saucers, radio-out keeps cockpit messages, and the cockpit, chart, warp, and HUD are easier to read. The plan of record is [DEVELOPMENT.md](DEVELOPMENT.md).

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
