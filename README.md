# evildojo-tmog

A from-scratch Linux reimplementation of Dave Plummer's **Task Manager
OG**, built for boxes the official AppImage refuses to run on. The
original 0.1.1 binary wants GLIBC 2.38 / GLIBCXX 3.4.31 (Ubuntu 24.04)
and Qt 6.8; this project needs nothing newer than Debian 12's stock
toolchain and Qt 5.15.

This is a clean-room behavioral rebuild: no code or assets from the
original were copied. The upstream AppImage was only inspected
statically (strings, symbol tables, linked-library analysis) to learn
*what* it shows, never *how*.

```
make
./evildojo-tmog
```

![evildojo-tmog Summary page: LED gauge cluster for CPU, clock, temperature and GPU, a dual-axis CPU overview graph, top processes by CPU, a full-width memory row, and mini panels for disks, network, energy, GPU and thermals](docs/screenshot-summary.png)

<sub>Summary page, Dark theme — 12-thread i5-12400, 125 GiB RAM behind a
ZFS ARC, RTX 3060 read through NVML.</sub>

## What you get

- Eight pages: **Summary** (the TMOG hero layout — LED gauge cluster,
  dual-axis CPU overview with glow traces, top processes, memory row,
  mini panels for disks/network/energy/GPU/thermals), **CPU**
  (aggregate + per-core grid, freq/governor), **Memory** (in-use
  graph, stacked composition bar, PSI pressure), **Disks** and
  **Network** (per-device dual-trace rate graphs), **Thermals**
  (CPU-package trend graph + every hwmon temp/fan/voltage),
  **Processes**, **System**.
- **NVIDIA GPU** metrics (busy %, VRAM, clock, power draw/limit) via
  NVML loaded with `dlopen` at runtime — no build-time dependency, and
  boxes without the driver just show a dash.
- Process table: sort by any column, live filter, **tree view** with
  parent/child indenting, **follow mode** that keeps the selected pid
  in view, and a right-click menu — End task, Force kill,
  Suspend/Resume, priority ladder (renice), copy command line.
- Six switchable themes (sidebar **Colors** button): Dark,
  Green/Amber/Blue phosphor, Mono, Light.
- Refresh cadence 0.5 / 1 / 2 s (sidebar **Settings** button).
- **ZFS-aware memory accounting**: reclaimable ARC (size − c_min) is
  counted as cache, matching what btop reports, instead of the kernel's
  MemAvailable which ignores ARC entirely.
- Settings persist to `~/.config/evildojo-tmog/settings.conf` (plain
  key=value; theme, refresh rate, sort, view toggles).

## CLI

```
./evildojo-tmog              # the GUI
./evildojo-tmog --snapshot   # one-shot terminal dashboard
./evildojo-tmog --self-test  # live sanity pass over every collector
./evildojo-tmog --smoke-gui  # offscreen GUI check (CI-able)
./evildojo-tmog --version
```

## Building

Requirements (Debian 12 names):

- `g++` with C++11 (gcc ≥ 4.8 era; built with 12.2) and GNU `make`
- `pkg-config`
- `qtbase5-dev` (Qt 5 Widgets — the only library dependency)

There is no cmake, qmake, autotools, or vendored code. The Makefile
invokes `moc` directly via pkg-config's `host_bins`. Linux-only by
design.

```
make            # -> ./evildojo-tmog
make test       # 499 fixture-based unit checks, no root, no Qt needed
make clean
```

Optional desktop entry:

```
sed "s|@BINDIR@|$PWD|" packaging/evildojo-tmog.desktop \
  > ~/.local/share/applications/evildojo-tmog.desktop
```

## Design

Two layers, deliberately separated:

- `src/core/` — a **zero-dependency** C++11 metrics library over
  `/proc` and `/sys`. Every collector is a pure parser over text or a
  fixture directory tree, unit-tested without root or a live procfs
  (`tests/`, plain assert harness, zero framework).
- `src/gui/` — a thin Qt 5 Widgets frontend. A 1 Hz-ish `Sampler`
  owns all state and histories; pages and graphs only read from it.

Verified with valgrind: the core suite frees every block ("no leaks
are possible"); the GUI smoke shows no losses outside a one-time Qt
platform-plugin allocation. Cold start to first sample ≈ 0.3 s.

## Non-goals

Windows/macOS, licensing/update checks, internet benchmarks, the disk
space scanner, and AppImage packaging. Services/Users pages are
skipped (no libsystemd/D-Bus dependency).

## License

MIT — see [LICENSE](LICENSE). Copyright © 2026 darkmage of evildojo
(Michael Bell).

## Credits and trademarks

"Task Manager OG" / TMOG is Dave Plummer's ([@davepl1968](
https://github.com/davepl)) product, and this project is neither
affiliated with nor endorsed by him — it exists because the official
build will not start on older Linux boxes. Only the feature list and
on-screen behavior were learned from the shipped AppImage; no upstream
code, artwork, or other assets are copied or redistributed here, and
none are included in this repository.
