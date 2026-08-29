# HANDOFF — session continuity note

Read this first in a fresh session, then `PLAN.md` (roadmap, source of
truth) and `docs/RECON.md` (original-binary analysis). Do not re-derive
anything those files already record.

## Where things stand (2026-08-29)

ALL phases (0–6) DONE. 499 unit checks green, build warning-free,
valgrind clean (see PLAN.md phase 5; phase 6 = Summary page).

Working app: `./evildojo-tmog` = Qt 5.15 Widgets GUI, eight pages
(Summary — the TMOG hero layout with gauge cluster / dual-axis CPU
overview / glow traces — then CPU, Memory, Disks, Network, Thermals,
Processes, System), 1 Hz sampler, right-click process actions (End
task / Force kill / Suspend / Resume / priority ladder / copy
cmdline), Tree + Follow toggles on the process list, sidebar Settings
(dialog: theme + refresh 0.5/1/2 s) and Colors (theme popup) buttons —
no menubar — settings persisted to ~/.config/evildojo-tmog/. NVIDIA
GPU metrics via dlopen'd NVML (no link-time dep). CLI: `--snapshot`
(terminal dashboard), `--self-test` (all collectors live),
`--smoke-gui` (offscreen check), `--version`.

Layout: `src/core/` zero-dep C++11 collectors (pure parsers over
/proc + /sys, every one fixture-tested), `src/gui/` Qt frontend,
`tests/` plain-assert suite + FixtureFS temp-tree helper.

## Post-phase-6 fixes

- 2026-08-29 — the headline temperature is the CPU package sensor
  (`tmog::select_cpu_temp()`), not the hottest hwmon reading, which was
  an NVMe drive and disagreed with btop. See the invariant below.
  User confirmed it live on the desktop (2026-08-29): Thermals now
  matches btop.

## Commands

```
make -j8            # build GUI binary (only target the user runs)
make test           # must stay green at every step
QT_QPA_PLATFORM=offscreen ./evildojo-tmog --smoke-gui   # automated GUI check
./evildojo-tmog --self-test
# after GUI changes, restart the user's window (X11 :0):
pkill -x evildojo-tmog; setsid ./evildojo-tmog >/dev/null 2>&1 &
```

Commit after each coherent chunk (user's standing rhythm), message body
explains what/why, end with the Claude Co-Authored-By line.

## NEXT

All planned non-stretch items are DONE through Phase 6 (Summary page +
TMOG visual identity: bloom traces, SegmentBar/Card, sidebar
Settings/Colors replacing the menubar). What remains is stretch /
optional — do only if the user asks:

- Battery/RAPL page (box has neither readable unprivileged — low prio)
- Popout graph windows; always-on-top toggle
- ncurses TUI frontend over the same core (`make tui`)
- Own icon artwork for the .desktop entry
- Recon extras: qrc resource extraction; run the original in an
  ubuntu:24.04 container for reference screenshots

## Invariants — do not break

- Plain GNU make only (hand-rolled moc rules via pkg-config host_bins;
  Qt objects need `-fPIC`). No cmake, no qmake. C++11. `-Wall -Wextra`
  clean. `src/core` and `tests` stay 100% Qt-free.
- Every new collector/parser = pure function + fixture test before use.
- Sampler histories/device vectors are allocated ONCE at first tick;
  GraphWidget holds raw pointers into them — never reallocate after.
- Memory numbers MUST pass through `apply_zfs_arc()` (box has a ~62 GiB
  ZFS ARC; kernel MemAvailable ignores it; user checks against btop
  1.4.7, which counts full ARC — our size−c_min reads ~3 GiB higher).
- Process CPU% = percent of TOTAL machine capacity (Windows TM style).
- The headline temperature (Thermals graph, Summary Temp gauge, overview
  temp trace, Summary Thermals card) is the CPU package via
  `tmog::select_cpu_temp()` — coretemp "Package id 0" on this box, which
  is what btop shows. Never headline the hottest sensor: the NVMe drives
  run ~30 °C hotter and hid the CPU trend. `hottest_c` still feeds the
  Summary subline and is the fallback when a box has no CPU sensor.
- Action APIs reject pid <= 0 (kill(0)/kill(-1) broadcast hazard).
- `squashfs-root/` (extracted proprietary AppImage) stays gitignored and
  uncommitted. Re-extract: `unsquashfs -offset 944632 -d squashfs-root
  TMOG-Task-Manager-Linux-x86_64.AppImage`.
- i5-12400 = 6 cores / 12 threads (correct; label reads cores-first on
  purpose — user once misread it). Services/Users pages: intentionally
  skipped, no libsystemd/D-Bus.
- Summary-page per-panel accents (CPU green, Clock red, Temp yellow,
  GPU blue, Memory magenta, Energy yellow, Thermals orange) are FIXED
  by design — TMOG's signature — do not wire them to the theme.
- NVML is dlopen("libnvidia-ml.so.1") at runtime ONLY; never add a
  link-time nvidia dependency (absent driver must degrade to ok=false).
- `summary.webp` (tmog.org hero screenshot, Dave's asset) stays
  local-only and gitignored — never commit it.

## Known limitations (accepted, in PLAN)

- Disk/interface lists fixed at first tick — hotplug needs app restart.
- Graph scaling math is inline in `GraphWidget::paintEvent`; extract to
  a testable model only when it grows (hover, axes).
- Battery/RAPL unreadable unprivileged on this box → those show as
  self-test warnings, not failures. Summary Energy panel shows NVML
  GPU draw instead, with a "needs root" note when nothing is readable.
- Summary scales are deliberately fixed, no autoscale: temp axis and
  thermal strips 0–110 °C, energy strip vs GPU power limit (250 W
  fallback), network strip vs a rolling session peak.
- Settings/Colors dialogs verified built + rendered; user has not yet
  confirmed click-through on a live session (2026-08-28).
