# M4mbaTask

A sleek, lightweight Linux system and process monitor built with C++11 & Qt 5 Widgets, featuring a dedicated GPU page (NVIDIA NVML + AMD/Intel DRM), 16 Tokyo Night & anime-inspired themes, and automatic GitHub Releases updates.

```bash
make
./M4mbaTask
```

![M4mbaTask logo](packaging/M4mbaTask.png)

## Features

- **9 Live Dashboard Pages**:
  - **Summary** — LED gauge cluster (CPU, clock, temp, GPU), dual-axis CPU overview graph, top processes, memory bar, and mini panels.
  - **CPU** — aggregate + per-core utilization grid, frequency & governor.
  - **GPU** — device selector dropdown, live NVIDIA metrics via runtime `dlopen("libnvidia-ml.so.1")` (NVML), plus AMD/Intel Linux DRM sysfs fallback (`/sys/class/drm`).
  - **Memory** — in-use graph, stacked composition bar (ZFS ARC-aware), PSI pressure.
  - **Disks** & **Network** — per-device dual-trace rate graphs.
  - **Thermals** — CPU package trend graph + all hwmon temp/fan/voltage readings.
  - **Processes** — sortable, filterable table with tree view, follow mode, End task / Force kill / Suspend / Resume / renice.
  - **System** — kernel, distro, CPU topology, uptime, load average.
- **16 Switchable Themes** (default: **Tokyo Night**): Tokyo Night, Tokyo Night Storm, Sakura Anime, Cyberpunk Neo, Catppuccin Mocha, Eva-01, Miku Cyber, Dracula, Kanagawa, Nord, Dark, Green/Amber/Blue phosphor, Mono, Light.
- **In-app Update Checker**: Top bar **`⟳ Check for Updates`** button checks GitHub Releases automatically via Qt5Network.
- **Refresh Cadence**: 0.5 / 1 / 2 s (sidebar **Settings** button).
- **Persistent Config**: `~/.config/M4mbaTask/settings.conf` (plain `key=value`).
- **Cute Kawaii Snake Logo** bundled into the app window, sidebar HUD header, desktop launcher, AppImage, and `.deb`.

## Downloads & Website

Download the latest **Linux AppImage** or **Debian/Ubuntu `.deb`** from [GitHub Releases](https://github.com/0xM4mba/m4mbatask/releases/latest).

The landing page lives in `website/` (Vercel-ready with strict CSP and security headers, auto-synced to GitHub Releases).

## CLI

```bash
./M4mbaTask              # Launch the GUI
./M4mbaTask --snapshot   # One-shot terminal dashboard
./M4mbaTask --self-test  # Live sanity pass over every collector
./M4mbaTask --smoke-gui  # Offscreen GUI check (CI-able)
./M4mbaTask --version
```

## Building from Source

Requirements:
- `g++` (C++11) and GNU `make`
- `pkg-config`
- Qt 5 Widgets + Network development packages:
  - Fedora: `sudo dnf install qt5-qtbase-devel`
  - Debian/Ubuntu: `sudo apt install qtbase5-dev`

```bash
make            # -> ./M4mbaTask
make test       # 516 unit checks (core only, no Qt or root needed)
make clean
```

### Packaging

```bash
# Build Debian/Ubuntu .deb
./packaging/build-deb.sh

# Build AppImage (requires appimagetool)
APPIMAGETOOL=/path/to/appimagetool-x86_64.AppImage ./packaging/build-appimage.sh
```

## License

MIT — see [LICENSE](LICENSE).
