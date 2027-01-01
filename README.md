# Space Patrol

**Vended by Grok Build**

A space-combat guest for The Lunduke Computer Operating System (LCOS). The play is the 1986 Atari XE cockpit-and-chart game: defend a home star system, warp from the system chart, and fight from the battle window.

Display name: **Space Patrol**. Binary: `space-patrol`. Unlicense.

LCOS itself: [https://github.com/BryanLunduke/LCOS](https://github.com/BryanLunduke/LCOS)

## Status

**0.4.0.** The M3 campaign: chart groups, city and station loss, energy, docking, and the four lose checks. Completing the development plan is **1.0**. The plan of record is [DEVELOPMENT.md](DEVELOPMENT.md).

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
