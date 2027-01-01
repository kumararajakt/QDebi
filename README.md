# QDebi

A modern, lightweight Debian (`.deb`) package installer built with **C++20**, **Qt 6 Quick / QML**, and **`libarchive`**, modeled after **GDebi**.

## Features

- **In-Process `.deb` Inspection**: Reads `debian-binary`, `control.tar.*`, and streams `data.tar.*` (`gz`, `xz`, `zst`, `bz2`) directly via `libarchive` without extracting temporary files to disk.
- **GDebi-Style Package View**:
  - **Description**: Formatted multi-paragraph description and clickable homepage link.
  - **Details**: Package name, version, installed version, architecture, maintainer, section, priority, sizes, and dependency fields.
  - **Included Files**: Live-searchable file list with permissions, symlink targets, and sizes.
- **APT/dpkg Integration**:
  - Checks architecture compatibility and compares against installed package versions.
  - Simulates dependency resolution (`apt-get --simulate`) and lists required package installs, upgrades, removals, or missing dependencies.
  - Installs, upgrades, reinstalls, downgrades (with confirmation), and removes packages using `pkexec` (`DEBIAN_FRONTEND=noninteractive`).
- **Error-Only Log Display**: Keeps installation/removal clean with only a progress bar and status phase; opens the expandable **Error Log** drawer (with **Copy Log**) only when an error occurs, keeping logs hidden on success or Polkit cancellation.
- **Desktop Integration**: Includes `qdebi.desktop`, scalable SVG icon, drag-and-drop support, and CLI file argument support.

## Requirements

- **CMake** >= 3.21, **Ninja**, **C++20** compiler (`g++` / `clang++`)
- **Qt 6** (>= 6.4): `Core`, `Gui`, `Widgets`, `Qml`, `Quick`, `QuickControls2`, `Concurrent`, `Test` (plus `qt6-svg` at runtime for the SVG window icon)
- **libarchive** (`libarchive-dev` on Debian/Ubuntu, `libarchive` on Arch Linux)
- **Runtime (Debian/Ubuntu)**: `apt`, `dpkg`, `pkexec` (`policykit-1`)

### Debian / Ubuntu

```bash
sudo apt install cmake ninja-build g++ pkg-config libarchive-dev \
  qt6-base-dev qt6-declarative-dev qt6-tools-dev libqt6svg6 policykit-1
```

### Arch Linux

```bash
sudo pacman -S cmake ninja gcc pkgconf libarchive qt6-base qt6-declarative qt6-svg polkit
```

## Build & Test

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To override the application version (used by `--version` and release builds):

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DQDEBI_VERSION=1.0.0
```

## Usage

Open a `.deb` package directly:

```bash
./build/qdebi /path/to/package.deb
```

Or launch with the built-in mock backend to preview UI states on systems without APT/dpkg:

```bash
./build/qdebi --mock --mock-scenario install /path/to/package.deb
```

Available `--mock-scenario` values: `install`, `upgrade`, `reinstall`, `downgrade`, `missing-deps`, `fail`, `cancel`.

## Install & `.deb` File Association

```bash
sudo cmake --install build --prefix /usr/local
sudo update-desktop-database /usr/local/share/applications
xdg-mime default qdebi.desktop application/vnd.debian.binary-package
```

## Automated Packaging & Releases

Pushing a `v*` git tag (e.g. `git tag v0.1.0 && git push origin v0.1.0`) triggers [packages.yml](.github/workflows/packages.yml), which sets the app version from the tag and builds:

- **Debian** (`.deb`) via `debian/`
- **Arch Linux** (`.pkg.tar.zst`) via `packaging/arch/PKGBUILD`
- **AppImage** (`.AppImage`) via `linuxdeploy`
- **Flatpak** (`.flatpak`) via `packaging/flatpak/org.qdebi.QDebi.yml`
