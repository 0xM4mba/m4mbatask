# evildojo-tmog — build plan

Goal (from CLAUDE.md): `make && ./evildojo-tmog` on this box (Debian 12,
gcc 12.2, glibc 2.36). Minimal dependencies, old-compiler friendly
(C++11, plain GNU make — no cmake, no qmake), Linux-only.

Architecture mirrors the original's good idea: a **zero-dependency metrics
core** (pure C++ over /proc + /sys, every parser is a pure function over
text/fixture input → unit-testable without root or live procfs) with a thin
frontend on top. Findings that drive this plan: `docs/RECON.md`.

Testing convention: every parser ships with fixture-based unit tests in
`tests/` (plain assert harness, no framework dependency). `make test` must
stay green at every checkbox. Live-system checks live behind
`./evildojo-tmog --self-test` (same trick the original uses).

## Phase 0 — Reconnaissance

- [x] Extract AppImage without executing it (unsquashfs at offset 944632)
- [x] Identify toolkit (Qt 6.8.3 Widgets), build origin (Ubuntu 24.04), and
      root cause of incompatibility (needs GLIBC_2.38 + GLIBCXX_3.4.31;
      box has 2.36 / 3.4.30)
- [x] Mine binary: data sources, metric namespace, actions, pages, D-Bus
      usage, Pro gating, CLI flags → `docs/RECON.md`
- [x] Inventory this box's toolchain and installed GUI toolkits
- [ ] (optional) Extract embedded qrc resources (UTF-16 rcc tree parser)
- [ ] (optional) Run original in ubuntu:24.04 container for reference
      screenshots + strace of its /proc access pattern

## Phase 1 — Scaffold

- [x] `.gitignore` (never commit `squashfs-root/`)
- [x] Plain Makefile: `make`, `make test`, `make clean`; C++11, -Wall -Wextra
- [x] Assert-based test harness (`tests/test_core.cpp`), zero deps
- [x] First two collectors compile and pass tests (proves the pattern):
  - [x] `/proc/stat` CPU sampler — tests: fixture parse (aggregate +
        per-cpu), delta→percent math, zero-delta guard, garbage input
  - [x] `/proc/meminfo` — tests: fixture parse, used% math, missing
        `MemAvailable:` fallback (free+buffers+cached)
- [x] `src/main.cpp`: two-sample CPU% + memory snapshot printer, `--version`
- [x] `--self-test`: live sanity pass over all registered collectors,
      exit 0/1 (mirrors original's flag)

## Phase 2 — Metrics core (zero-dep, one checkbox = code + unit test) — DONE

- [x] `/proc/loadavg` + `/proc/uptime` — test: fixture parse
- [x] `/proc/cpuinfo` + `/sys/devices/system/cpu/**/cpufreq` — model name,
      socket/core/thread topology, base/max/current freq, governor, driver —
      test: fixture dir tree (fake sysfs root passed as parameter)
- [x] `/proc/vmstat` + `/proc/pressure/*` (PSI) — test: fixture; pressure
      "some/full avg10/avg60/avg300" line format; cpu-style some-only
- [x] Process enumeration `/proc/[pid]/stat` — test: **comm containing
      spaces/parens** (`(tmux: server)`, `((sd-pam))`); state, ppid,
      utime/stime, nice, threads, starttime, rss
- [x] `/proc/[pid]/status|statm|cmdline` supplement (uid→user, VmSwap,
      argv with NUL separators) — test: fixtures incl. empty cmdline
      (kernel threads → bracket name); fake proc root end-to-end
- [x] Per-process CPU% between snapshots + process tree (ppid chains) —
      test: synthetic two-sample delta; orphan-surfaces-at-root case
- [x] Sort/filter model shared by frontends (`ProcessRow`, by
      cpu/mem/pid/name/user/threads; substring filter over
      name/cmdline/user/pid) — test: deterministic pid tiebreak in both
      directions, case-insensitive name sort and filter
- [x] `/proc/diskstats` + `/sys/class/block` (model, rotational, scheduler,
      partition flag) — test: fixture; sectors→bytes (×512),
      rate-from-delta, util clamp, wrap guard
- [x] `/proc/net/dev` per-interface rx/tx rates — test: fixture;
      counter-wrap guard
- [x] `/sys/class/net/*` link details (speed, operstate, mtu, address,
      loopback/wifi/ethernet kind) — test: fixture dir
- [x] `/sys/class/hwmon` temps/fans/voltages (labels, millidegree scaling,
      label fallback, faulted-sensor skip) — test: fixture dir
- [x] `/sys/class/power_supply` battery (charge_pct, power_w, cycle_count,
      time_remaining_s; both energy/power and charge/current ACPI variants)
      — test: fixture dir, µW/µAh unit conversions
- [x] `/sys/class/powercap` RAPL energy_uj → watts — test: delta +
      `max_energy_range_uj` wraparound + unknown-range refusal
- [x] `/proc/net/{tcp,tcp6,udp,udp6,unix}` socket tables + socket-inode →
      pid map from `/proc/[pid]/fd` — test: fixture (host-endian hex IP
      decode, ipv6 `::` compression), symlink fixture for the fd walk;
      permission-denied tolerated at runtime
- [x] System info (uname, hostname, os-release, boot time) — test: fixture
- [x] History ring buffer + RateTracker with caller-supplied clock (the
      scrolling graphs' data; the periodic drive will be the frontend's
      QTimer in phase 4) — test: fake clock, capacity eviction,
      min/max/latest, counter-reset re-baseline
- [x] Wire every collector into `--self-test` (hardware-dependent ones warn
      instead of failing: battery, rapl, hwmon, psi, cpufreq)
- [x] ZFS ARC awareness (2026-08-28, user report: "used" differed from
      btop): parse `/proc/spl/kstat/zfs/arcstats`, fold reclaimable ARC
      (size − c_min) into available/cached — btop's zfs_arc_cached view.
      Kernel MemAvailable ignores ARC, so this box showed 89% used when
      62 GiB of it was ARC cache. Tests: parse + apply + clamp + no-ZFS

## Phase 3 — Actions (each: code + test using a spawned child process) — DONE

- [x] terminate/kill primitives + `end_task` SIGTERM→SIGKILL escalation
      (blocking; documented) — tests: reap child by signal; a
      SIGTERM-ignoring child (pipe-handshake spawn) gets SIGKILLed; a
      compliant child never sees SIGKILL
- [x] suspend/resume (SIGSTOP/SIGCONT) — test: child observed T ↔ S via
      /proc/[pid]/stat (bounded polling)
- [x] renice via get/setpriority (errno=0 disambiguation for nice -1) —
      test: raise always works; lowering back fails EPERM/EACCES
      unprivileged (asserted to succeed if the suite runs as root)
- [x] safety: every entry point rejects pid <= 0 (kill(0)/kill(-1) are
      group/broadcast signals) — tested
- [x] Decided: Services/Users pages are SKIPPED in v1 (option a). No
      libsystemd link, no D-Bus. Revisit only if wanted later via
      shelling out to systemctl/loginctl.

## Phase 4 — Frontend

- [x] **DECISION (user, 2026-08-28)**: **Qt 5.15 Widgets** — already
      installed on this box, same widget paradigm as the original (easy
      layout parity), C++11-compatible, hand-written Makefile rules calling
      `moc` directly (still no qmake/cmake). The core stays
      frontend-agnostic; an ncurses TUI can come later via `make tui`.
- [x] Main window shell: sidebar nav + page stack + status footer
      (v1 2026-08-28: pulled forward before phase 3 so the box shows a
      window; `--snapshot` keeps the old terminal dashboard,
      `--smoke-gui` + QT_QPA_PLATFORM=offscreen is the automated check)
- [x] Scrolling-history graph widget fed by core ring buffers (v1: newest
      pinned right, quarter grid, gradient fill; mapping math currently
      inline in paintEvent — extract + unit test when it grows hover/scales)
- [x] Processes page v1: sortable (header-click, deterministic core sort) +
      filterable table, selection preserved by pid across refreshes,
      cmdline tooltip
- [x] Processes page context menu (2026-08-28): End task, Force kill,
      Suspend/Resume (enabled by current state), Set priority ladder
      (High→Idle with current nice checked), Copy command line; failures
      surface strerror in a dialog; stopped rows tint amber, zombies red
- [x] Processes page v2 remainder (2026-08-28): Tree toggle — core
      `tree_rows()` depth-first flatten (sibling order = active sort key,
      filtered-out parents float children to root, ppid-cycle rows
      surface flat; unit-tested) rendered with `└─` indents; Follow
      checkbox keeps the selected pid centered as the list resorts
- [x] CPU page v1: aggregate + per-logical-core grid, model/topology
      header, freq/governor/load footer (uptime lives in the status bar)
- [x] Memory page v1: in-use graph + available/cached/buffers/swap readout
- [x] Memory page v2 (2026-08-28): stacked composition bar (in use / zfs
      arc / cached / buffers / free; core `mem_composition()` over the
      RAW meminfo with ARC carved out of used, clamped, unit-tested) +
      legend, and memory PSI some/full avg10/60/300 line
- [x] Disk page (2026-08-28): per-physical-disk dual-trace graphs (read
      green / write amber, autoscaled), model/kind/capacity title, live
      rates + busy%. loop/ram/zram/zd* (zvols) filtered out. Device list
      fixed at first tick — hotplug needs an app restart for now
- [x] Network page (2026-08-28): per-interface rx/tx graphs + totals,
      kind/operstate/speed/MAC identity line; lo excluded; interface list
      fixed at first tick (new veths need a restart)
- [x] Thermals page (2026-08-28): CPU-package trend graph + all hwmon
      readings (temps/fans/voltages) grouped by chip, refreshed in place
  - [x] `select_cpu_temp()` (2026-08-29): headline temperature is the CPU
        package (coretemp "Package id 0", AMD Tctl/Tdie, ARM cpu_thermal,
        hottest core, acpitz — in that order), not the hottest sensor.
        Hottest was an NVMe drive 30° above the CPU and disagreed with
        btop; the graph, the Summary Temp gauge and the overview temp
        trace all follow the package now, and the tracked sensor is bold
        in the Thermals list. Verified live by the user against btop
        (2026-08-29)
- [ ] Battery/Energy page: RAPL watts + battery status (skip gracefully on
      desktops without either; this box has neither readable unprivileged —
      low priority)
- [x] System page (2026-08-28): hostname, distro, kernel/arch, CPU,
      memory total, boot time, live uptime/load/task count
- [x] Theme engine (2026-08-28): six palettes (Dark default, Green/Amber/
      Blue phosphor, Mono, Light) switchable at runtime (was View →
      Theme; phase 6 moved this to the sidebar Colors button);
      stylesheet generated from the Theme struct, muted labels restyle
      through a [muted] property, graphs' secondary trace + ARC segment
      moved to theme().accent2; --smoke-gui applies all six palettes
- [x] Settings persistence (2026-08-28): core settings module (key=value
      parse/serialize, deterministic order, '#' comments, first-'='
      split; XDG settings_path; save creates the app dir) with parse +
      int-fallback + exact round-trip + file round-trip tests. GUI
      app_settings() singleton saves on every change. Persisted: theme,
      refresh_ms, proc sort key/direction, tree, follow
- [x] Refresh-rate control (2026-08-28): 0.5/1/2 s (was View → Refresh
      rate; phase 6 moved this into the sidebar Settings dialog), live
      via Sampler::set_interval (rate math is wall-clock based so any
      cadence stays correct), persisted as refresh_ms
- [ ] Popout graph windows (stretch)
- [ ] Always-on-top toggle (stretch)

## Phase 5 — Fit & finish

- [x] GUI construction check exists: `--smoke-gui` under
      QT_QPA_PLATFORM=offscreen builds the window, samples 3 ticks, exits 0
- [x] Leak pass (2026-08-28): valgrind on run-tests — "All heap blocks
      were freed, no leaks are possible", 0 errors (main + forked test
      children); on --smoke-gui — only a one-time 368-byte record inside
      Qt's offscreen platform plugin, nothing from our code. Startup:
      --snapshot 0.3 s wall; window to first sample well under 1 s
- [x] README with build instructions + packaging/evildojo-tmog.desktop
      (@BINDIR@ template; no icon artwork yet — generic system icon)
- [ ] (stretch) second frontend: ncurses TUI sharing the same core

## Phase 6 — Summary page + TMOG visual identity

Reference: `summary.webp` (tmog.org hero screenshot, local-only — do NOT
commit; it is Dave's asset). Signature look: per-panel accent colors
independent of the app theme (CPU green, Clock red, Temp yellow, GPU
blue, Memory magenta, Energy yellow, Thermals orange), LED-segment
meters, and a glow/bloom on every lit element and trace.

- [x] Core: `cpu_kernel_percent(prev, cur)` — (system+irq+softirq) share
      of the interval — test: synthetic deltas, zero-delta guard
- [x] Core: `parse_nvidia_information` for
      /proc/driver/nvidia/gpus/*/information (Model line) — fixture test
- [x] Core: NVML reader via dlopen("libnvidia-ml.so.1") — no link-time
      dependency; busy%, vram%, temp, power W + limit, clock, name.
      Live-only (an ioctl API — nothing to fixture-parse); absent lib →
      ok=false; surfaced in --self-test as warn. Box: RTX 3060, lib
      present, card0 driver=nvidia (i915 sysfs NOT available here)
- [x] GUI: glow rendering — layered low-alpha wide strokes under every
      GraphWidget trace (the bloom from the screenshot), all pages
- [x] GUI: SegmentBar widget — LED-segment meter, vertical + horizontal,
      dim unlit segments in the accent hue, glowing lit block
- [x] GUI: Card container — rounded panel, accent-tinted border + wash,
      title left / live value right, body layout
- [x] Sampler: kernel% + its history; GpuSample refreshed per tick
- [x] GUI: SummaryPage (nav "Summary", first + default landing)
  - [x] Gauge cluster: CPU / Clock / Temp / GPU vertical bars + values
  - [x] CPU Overview card: triple glow trace — utilization green +
        kernel red on 0–100% left axis, CPU package temp amber on 0–110°
        right axis; legend; logical-processor + governor footer
  - [x] Top CPU processes card: top 12 by CPU (PID, name, CPU%, mem),
        process total in the header
  - [x] Memory Utilization card, full row: vertical used% bar + glowing
        trace + "used / total" header + available·cached·swap footer
  - [x] Mini row: Disks (aggregate R/W, busiest-disk util strip),
        Network (aggregate R/S, strip vs rolling max), Energy (GPU power
        draw W vs limit via NVML; RAPL is root-only on this box)
  - [x] Mini row: GPU (name · clock, busy strip), Thermals (CPU package
        °C strip vs 110°, hottest sensor on the subline) — NPU skipped,
        none on this box
- [x] GUI: sidebar bottom-left Settings + Colors buttons (replace the
      menubar): Colors = theme popup menu, Settings = dialog with
      refresh rate + theme, same persisted keys
- [x] --smoke-gui exercises SummaryPage + all six themes; README/HANDOFF
      refreshed; summary.webp gitignored

## Non-goals (deliberate)

Pro licensing/Ed25519, update checks, internet benchmark, video/multimedia,
installed-apps inventory, disk-space scanner, AppImage packaging,
Windows/macOS, NUMA views (box-dependent; add only if this box has >1 node).
