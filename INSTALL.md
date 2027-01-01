# Installing Space Patrol

| Artifact | Who it is for |
|---|---|
| **`.deb`** | LCOS, Devuan Excalibur, Debian Trixie. Preferred. |
| **Source tarball** | Distro packagers and `meson setup && ninja install`. |
| **AppImage** | Distros that do not install `.deb` files. gtkmm only. |
| **Git build** | Developers. See below. |

Version comes from `meson.build` (currently `1.2.1`). Completing the development plan is `1.0.0`.

## Runtime needs

GTK 3 / gtkmm-3.0, plus GStreamer plugins for the original effects.

On Debian / Devuan / LCOS:

```
sudo apt install libgtkmm-3.0-1t64 gstreamer1.0-plugins-base gstreamer1.0-plugins-good gstreamer1.0-pulseaudio
```

Pulse is preferred. ALSA (`gstreamer1.0-alsa`) is the fallback. If the sink fails to open, the game keeps running silent.

## 1. Debian package

```
sudo apt install ./dist/space-patrol_1.2.1-1_amd64.deb
```

From this tree:

```
./scripts/release.sh deb
```

## 2. Source tarball

```
./scripts/release.sh tarball
tar -xf dist/space-patrol-1.2.1.tar.xz
cd space-patrol-1.2.1
meson setup build
meson compile -C build
sudo meson install -C build
```

## 3. AppImage

`linuxdeploy` must be on `PATH` (`~/.local/bin/linuxdeploy` is the usual place).

```
./scripts/release.sh appimage
```

## 4. Git build

```
sudo apt install build-essential meson ninja-build pkg-config g++ libgtkmm-3.0-dev libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev
meson setup build
meson compile -C build
meson test -C build
./build/space-patrol
```
