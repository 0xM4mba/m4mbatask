# RECON — TMOG Task Manager 0.1.1 (Linux AppImage)

First-pass reverse-engineering notes, 2026-08-28. All findings derive from
static analysis of `TMOG-Task-Manager-Linux-x86_64.AppImage` (no code was
executed) plus the public site `www.tmog.org`.

## The artifact

- `TMOG-Task-Manager-Linux-x86_64.AppImage`, 53 MB, AppImage type 2
  (static-pie runtime + embedded squashfs at byte offset **944632**).
- Extract without executing:
  `unsquashfs -offset 944632 -d squashfs-root TMOG-Task-Manager-Linux-x86_64.AppImage`
  (offset = ELF `e_shoff` 942712 + 30×64 section headers).
- App id `com.tmog.taskmanager`, version **0.1.1** (beta), by Plummer's
  Software LLC. Homepage `github.com/PlummersSoftwareLLC/TMOG` (**404 — repo
  is private**), product site `www.tmog.org`.
- License: proprietary "TASK MANAGER TMOG BETA LICENSE" (personal evaluation
  use; no redistribution). See "Legal posture" below.

## Why it will not run on this box

Main binary `usr/bin/tmog-task-manager` (7.5 MB, stripped, PIE):

| Requirement (binary)        | This box (Debian 12)        | Verdict |
|-----------------------------|-----------------------------|---------|
| `GLIBC_2.38` symbols        | glibc **2.36**              | FAIL    |
| `GLIBCXX_3.4.31` (gcc 13)   | gcc 12.2 → GLIBCXX 3.4.30   | FAIL    |
| Qt 6.8.3 (bundled)          | n/a (bundled)               | ok      |

glibc/libstdc++ are **not** bundled in the AppImage (they never are), so the
dynamic loader rejects the binary before `main()`. Built on Ubuntu 24.04
(bundled doc dirs show `t64` package suffixes: `libflac12t64`,
`libmpg123-0t64`, …) with the official Qt 6.8.3 distribution (ICU 73,
"by GCC 10.3.1 Red Hat" build banner). Nothing short of a distro upgrade or a
container makes the stock binary run here — hence this project.

## Architecture (as leaked by the binary + notices)

Three native clients over one shared C++ core ("shared C++ core keeps models,
actions, serialization, and metric semantics aligned"):

- macOS: Swift + AppKit; Windows: native Win32; **Linux: C++ + Qt 6 Widgets**
  (no QML in app code — the binary links Widgets/Gui/Core directly; the
  bundled Qml/Quick libs are just linuxdeploy chasing the FFmpeg media
  plugin's deps).
- `THIRD_PARTY_NOTICES.md` leaks real tree paths:
  - `src/core/src/` — the shared core
  - `src/core/src/Sha2.cpp` — first-party SHA-512
  - `src/core/src/third_party/Ed25519Verify.cpp` — TweetNaCl verify-only,
    used to check TMOG **Pro** license signatures
  - `TaskManagerWindowPages.cpp` — Linux client pages, custom-drawn glyphs
  - `assets/icons/fluent/` (Microsoft Fluent, MIT), `assets/icons/tmog/`
- Fonts: **Michroma** (display/brand) + **Selawik** Regular/Semilight/
  SemiBold/Bold (Microsoft's open Segoe-alike). Both SIL OFL 1.1.
- App icon is AI-generated (C2PA manifests for "gpt-image" and "Grok
  Imagine" are embedded in the binary's resources).

### Direct link dependencies of the app binary

`Qt6Widgets Qt6Gui Qt6Core Qt6Svg Qt6Network Qt6OpenGL Qt6Multimedia
libsystemd stdc++ m gcc_s c` — with RUNPATH `$ORIGIN/../lib`.

What each is actually for:

- **Qt6Svg** — Fluent icon rendering.
- **Qt6Network** — HTTP user-agents found: `TMOG-UpdateCheck`,
  `TMOG-Internet-Benchmark`; plus Pro "authorization service" checks.
- **Qt6Multimedia** (+ bundled FFmpeg 7 stack) — plays video somewhere
  (env var `TMOG_SELF_TEST_REQUIRE_VIDEO`), likely splash/branding.
- **libsystemd** — direct `sd_bus_*` calls (`sd_bus_open_system`,
  `call_method`, `get_property_string/trivial`, message container walk) to
  `org.freedesktop.systemd1{,.Manager,.Service}` (Services page) and
  `org.freedesktop.login1{,.Manager,.Session}` (Users/sessions page).

## Data sources (the real spec for our core)

Read by the original, verbatim from strings:

```
/proc/stat            /proc/cpuinfo         /proc/loadavg
/proc/meminfo         /proc/vmstat          /proc/pressure/memory
/proc/diskstats       /proc/net/dev
/proc/net/tcp  /proc/net/tcp6  /proc/net/udp  /proc/net/udp6  /proc/net/unix
/sys/devices/system/cpu            (incl. cpufreq: base_frequency,
                                    cpuinfo_max_freq, scaling_driver,
                                    scaling_governor)
/sys/class/block      /sys/dev/block        (attrs: device/model,
                                    device/serial, device/wwid, dm/uuid,
                                    md/uuid, queue/rotational,
                                    queue/scheduler, device/cpulist)
/sys/class/net        /sys/class/hwmon
/sys/class/powercap   (RAPL energy → watts)
/sys/class/power_supply
```

Plus (implied by per-process features): `/proc/[pid]/stat|statm|status|
cmdline|exe` and socket-inode→pid mapping for the socket inspector.

## Metric namespace (from strings, complete as found)

```
cpu.package.utilization.busy_pct / .kernel_pct
cpu.package.frequency.base_hz / .average_effective_hz / .average_reported_hz
cpu.package.power_w         cpu.cores.power_w
cpu.package.temperature_c   cpu.voltage.average_core_v
cpu.package.topology.physical_core_count / .socket_count
cpu.policy.minimum_frequency_hz / .maximum_frequency_hz
cpu.policy.energy_performance_bias
memory.physical.total_bytes / .used_bytes / .available_bytes / .in_use_bytes
memory.physical.capacity_bytes   memory.cached_bytes
memory.pressure_pct   memory.utilization.used_pct
memory.swap.total_bytes / .used_bytes
network.rx_bytes_total / tx_bytes_total / utilization_pct
storage.activity_pct  storage.capacity_bytes  volume.used_pct
storage.read_bytes_total / write_bytes_total
storage.temperature.composite_c  storage.life_used_pct
storage.power_cycle_count
storage.health.available_spare_pct / .critical_warning
storage.smart.data_read_bytes / .data_written_bytes
storage.smart.host_read_commands / .host_write_commands
gpu.utilization_pct  gpu.clock.graphics_hz / .graphics_maximum_hz
gpu.clock.memory_hz / .memory_maximum_hz
gpu.power.board_w / .board_limit_w
gpu.temperature.main_c / .hotspot_c / .soc_c
gpu.video_decode.utilization_pct / video_encode.utilization_pct
accelerator.memory.local.capacity_bytes / .resident_bytes  (VRAM)
accelerator.memory.nonlocal.*                              (GTT)
npu.utilization_pct  npu.activity_pct  npu.power_w
battery.charge_pct  battery.power_w  battery.cycle_count
battery.time_remaining_s
system.power.input_w
```

Provider tags: `linux.hwmon`, `linux.memory.hardware`, `hardware.telemetry`,
`gpu.telemetry`, `disk.capacity`, `disk.performance`.

## Actions (process/service verbs)

Keys: `actions.terminate`, `actions.suspend`, `actions.resume`,
`actions.priority`; failure keys `action.signal.failed`,
`action.priority.failed`, `action.service.failed`, `action.session.failed`,
`action.unsupported.linux`, `action.worker.exception` (actions run on a
worker). UI verbs seen: Suspend, Resume, Set priority, Start, Restart,
Open file location, Go to details, Copy, Expand/Collapse all.

## UI surface

- Pages (strings + site): **Processes** (tree view, filtering, sorting,
  "follow mode", native verbs), **CPU** (overall / per-logical-processor /
  NUMA views), **Memory** (pressure, composition, swap), **Disk/Storage**
  (unified or per-device), **Network**, **Graphics/GPU**, **Temperatures/
  Thermals**, **Battery/Energy**, **Services**, **Users**, **Startup apps**,
  **System**, **About**, Settings.
- "60 FPS live meters", "Instantaneous VFD meter at display cadence" —
  retro VFD-style instantaneous meters + scrolling history graphs.
- Themes: Light, Dark, **Green phosphor**, **Amber phosphor**, **Blue
  phosphor**, Mono. Qt dynamic-property hooks: `tmogDisplayHeading`,
  `tmogDisplayTint`, `tmogMuted`, `tmogTintedIcon`.
- "TMOG Popout" — detachable graph windows. "Always on top" toggle.
  "Run new task" dialog.
- CLI: `--self-test` (prints `self-test FAILED: %s`, exit code driven; env
  `TMOG_SELF_TEST_REQUIRE_VIDEO`).
- Sampling engine log line: `tmog: snapshot dropped (%s); %llu so far`.

### Pro-gated (free beta shows teaser pages)

Benchmarks ("TMOG Score", baselined to 100 vs a reference machine; CPU, GPU,
Internet, disk), installed-applications inventory, disk-space scanner
(largest files/types), live socket inspector ("sockets, endpoints, exposure,
and owning processes"), full sensor statistics. Gate = Ed25519-signed
license, `tmogProEnabled`.

## Legal posture for this project

The binary is proprietary; the beta license forbids redistribution. Our
rebuild is a **behavioral reimplementation for personal interoperability on
one machine**: we write all code fresh, copy no code, no assets, no
trademarks from the artifact. `squashfs-root/` stays gitignored and
uncommitted. If we want the same fonts/icons they are separately available
upstream under OFL 1.1 (Michroma, Selawik) and MIT (Fluent System Icons).
We do not reimplement: Pro licensing, update checks, telemetry upload,
benchmarks-as-a-service.

## This box (build target)

Debian 12 bookworm, kernel 6.1, glibc 2.36, **gcc/g++ 12.2** (C++17 ok),
GNU make 4.3, cmake 3.25 (unused — plain make only).
Dev libs already installed: **Qt 5.15.8** (qtbase5-dev), SDL2 2.26.5,
ncurses 6.4 (w ide), GTK3 3.24, X11/xcb. Qt 6 NOT installed (apt would have
6.4.2).

## Open recon items (optional, not blocking)

- [ ] Parse the embedded Qt `rcc` resource tree out of `.rodata` (names are
      stored UTF-16, invisible to `strings`) for the exact asset inventory.
- [ ] Run the original in a glibc≥2.38 container (podman/docker,
      `ubuntu:24.04`) with X forwarding to screenshot reference layouts and
      capture runtime behavior (`--self-test` output, config file it writes,
      strace of /proc read cadence).
- [ ] Diff `.deb` / `.tar.gz` distributions from tmog.org against the
      AppImage for extra docs or default configs.
