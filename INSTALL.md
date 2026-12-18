# Installing Code-It

| Artifact | Who it is for |
|---|---|
| **`.deb`** | LCOS, Devuan Excalibur, Debian Trixie. Preferred. |
| **Source tarball** | Distro packagers and `meson setup && ninja install`. |
| **AppImage** | Distros that do not install `.deb` files. gtkmm only. |
| **Git build** | Developers. See below. |

Version comes from `meson.build` (currently `13.0.0`).

## Runtime needs

GTK 3 / gtkmm-3.0.

On Debian / Devuan / LCOS:

```
sudo apt install libgtkmm-3.0-1t64
```

## 1. Debian package

```
sudo apt install ./dist/code-it_13.0.0-1_amd64.deb
```

From this tree:

```
./scripts/release.sh deb
```

## 2. Source tarball

```
./scripts/release.sh tarball
tar -xf dist/code-it-13.0.0.tar.xz
cd code-it-13.0.0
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
sudo apt install build-essential meson ninja-build pkg-config g++ libgtkmm-3.0-dev
meson setup build
meson compile -C build
meson test -C build
./build/code-it
```
