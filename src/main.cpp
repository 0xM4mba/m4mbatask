// evildojo-tmog -- reconstruction of Task Manager OG for one particular box.
// Default mode launches the Qt 5.15 Widgets frontend; --snapshot keeps the
// terminal dashboard, --self-test checks every collector live.

#include "gui/run.h"

#include "core/arcstats.h"
#include "core/battery.h"
#include "core/cpuinfo.h"
#include "core/diskstats.h"
#include "core/gpu.h"
#include "core/hwmon.h"
#include "core/loadavg.h"
#include "core/meminfo.h"
#include "core/netdev.h"
#include "core/pressure.h"
#include "core/process.h"
#include "core/process_table.h"
#include "core/proc_stat.h"
#include "core/rapl.h"
#include "core/sockets.h"
#include "core/sysinfo.h"
#include "core/vmstat.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>

#include <unistd.h>

namespace {

const char* const kVersion = "0.1.0";

void sleep_ms(long ms) {
    timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, 0);
}

void print_bar(double pct, int width) {
    int fill = static_cast<int>(pct / 100.0 * width + 0.5);
    if (fill > width)
        fill = width;
    std::printf("[");
    for (int i = 0; i < width; ++i)
        std::putchar(i < fill ? '|' : ' ');
    std::printf("]");
}

int snapshot() {
    tmog::CpuSample a = tmog::read_proc_stat();
    std::vector<tmog::ProcessInfo> procs_a = tmog::read_all_processes();
    if (!a.ok) {
        std::fprintf(stderr, "evildojo-tmog: cannot read /proc/stat\n");
        return 1;
    }
    sleep_ms(250);
    tmog::CpuSample b = tmog::read_proc_stat();
    std::vector<tmog::ProcessInfo> procs_b = tmog::read_all_processes();
    tmog::MemInfo mem = tmog::read_meminfo();
    tmog::ArcStats arc = tmog::read_arcstats();
    tmog::apply_zfs_arc(mem, arc);
    if (!b.ok || !mem.ok) {
        std::fprintf(stderr, "evildojo-tmog: cannot read /proc\n");
        return 1;
    }

    tmog::SystemInfo si = tmog::read_system_info();
    tmog::CpuInfo ci = tmog::read_cpuinfo();
    std::printf("evildojo-tmog %s -- %s (%s, linux %s)\n", kVersion,
                si.hostname.c_str(), si.distro.c_str(), si.kernel.c_str());
    if (ci.ok)
        std::printf("%s -- %d cores / %d logical processors / %d socket%s\n\n",
                    ci.model_name.c_str(), ci.physical_cores, ci.logical_cpus,
                    ci.sockets, ci.sockets == 1 ? "" : "s");

    double total = tmog::cpu_percent(a.aggregate, b.aggregate);
    std::printf("CPU   %5.1f%% ", total);
    print_bar(total, 40);
    std::printf("\n");
    size_t n = a.cpus.size() < b.cpus.size() ? a.cpus.size() : b.cpus.size();
    for (size_t i = 0; i < n; ++i) {
        double pct = tmog::cpu_percent(a.cpus[i], b.cpus[i]);
        std::printf("cpu%-3zu%5.1f%% ", i, pct);
        print_bar(pct, 40);
        std::printf("\n");
    }

    std::printf("\nMEM   %5.1f%% ", tmog::mem_used_pct(mem));
    print_bar(tmog::mem_used_pct(mem), 40);
    std::printf("  %.1f / %.1f GiB", tmog::mem_used_kib(mem) / (1024.0 * 1024.0),
                mem.total_kib / (1024.0 * 1024.0));
    if (arc.ok)
        std::printf("  (zfs arc %.1f GiB as cache)",
                    arc.size_bytes / (1024.0 * 1024.0 * 1024.0));
    std::printf("\n");
    if (mem.swap_total_kib > 0) {
        unsigned long long swap_used = mem.swap_total_kib - mem.swap_free_kib;
        double pct = 100.0 * swap_used / mem.swap_total_kib;
        std::printf("SWAP  %5.1f%% ", pct);
        print_bar(pct, 40);
        std::printf("  %.1f / %.1f GiB\n", swap_used / (1024.0 * 1024.0),
                    mem.swap_total_kib / (1024.0 * 1024.0));
    }

    tmog::LoadAvg load = tmog::read_loadavg();
    tmog::Uptime up = tmog::read_uptime();
    if (load.ok && up.ok) {
        long s = static_cast<long>(up.uptime_s);
        std::printf("\nload %.2f %.2f %.2f   %ld tasks   up %ldd %02ld:%02ld\n",
                    load.one, load.five, load.fifteen, load.total_tasks,
                    s / 86400, (s % 86400) / 3600, (s % 3600) / 60);
    }

    unsigned long long jiffies_delta =
        b.aggregate.total() - a.aggregate.total();
    std::vector<tmog::ProcessRow> rows =
        tmog::make_rows(procs_a, procs_b, jiffies_delta);
    tmog::sort_rows(rows, tmog::SORT_CPU, true);
    std::printf("\n%7s %-10s %6s %9s  %s\n", "PID", "USER", "CPU%", "MEM",
                "NAME");
    for (size_t i = 0; i < rows.size() && i < 5; ++i) {
        const tmog::ProcessRow& r = rows[i];
        std::printf("%7d %-10.10s %5.1f%% %8.1fM  %s\n", r.pid,
                    r.user.c_str(), r.cpu_pct,
                    r.rss_bytes / (1024.0 * 1024.0), r.name.c_str());
    }
    return 0;
}

// --self-test: live sanity pass over every collector. Hardware-dependent
// sources (battery, rapl, hwmon, psi, cpufreq) warn instead of failing so
// the same binary stays green in VMs and containers.
struct SelfTest {
    int hard_fails;
    SelfTest() : hard_fails(0) {}

    void fail(const char* what, const char* detail) {
        std::printf("[FAIL] %-12s %s\n", what, detail);
        ++hard_fails;
    }
    void ok(const char* what, const char* fmt, ...) {
        std::printf("[ ok ] %-12s ", what);
        va_list ap;
        va_start(ap, fmt);
        std::vprintf(fmt, ap);
        va_end(ap);
        std::printf("\n");
    }
    void warn(const char* what, const char* detail) {
        std::printf("[ -- ] %-12s %s\n", what, detail);
    }
};

int self_test() {
    SelfTest t;

    tmog::CpuSample a = tmog::read_proc_stat();
    if (!a.ok || a.cpus.empty() || a.aggregate.total() == 0) {
        t.fail("cpu", "/proc/stat unreadable or empty");
    } else {
        sleep_ms(100);
        tmog::CpuSample b = tmog::read_proc_stat();
        double pct = tmog::cpu_percent(a.aggregate, b.aggregate);
        if (!b.ok || b.aggregate.total() < a.aggregate.total())
            t.fail("cpu", "jiffies not monotonic");
        else if (pct < 0.0 || pct > 100.0)
            t.fail("cpu", "percent out of range");
        else
            t.ok("cpu", "%zu cpus, %.1f%%", a.cpus.size(), pct);
    }

    tmog::MemInfo mem = tmog::read_meminfo();
    tmog::ArcStats arc = tmog::read_arcstats();
    tmog::apply_zfs_arc(mem, arc);
    if (!mem.ok || mem.total_kib == 0 || mem.available_kib > mem.total_kib)
        t.fail("memory", "/proc/meminfo unreadable or implausible");
    else
        t.ok("memory", "%.1f GiB total, %.1f%% used%s",
             mem.total_kib / (1024.0 * 1024.0), tmog::mem_used_pct(mem),
             arc.ok ? " (zfs-arc adjusted)" : "");

    tmog::LoadAvg load = tmog::read_loadavg();
    if (!load.ok || load.total_tasks <= 0)
        t.fail("loadavg", "/proc/loadavg unreadable");
    else
        t.ok("loadavg", "%.2f %.2f %.2f", load.one, load.five, load.fifteen);

    tmog::Uptime up = tmog::read_uptime();
    if (!up.ok || up.uptime_s <= 0)
        t.fail("uptime", "/proc/uptime unreadable");
    else
        t.ok("uptime", "%.0f s", up.uptime_s);

    tmog::CpuInfo ci = tmog::read_cpuinfo();
    if (!ci.ok || ci.logical_cpus <= 0)
        t.fail("cpuinfo", "/proc/cpuinfo unreadable");
    else
        t.ok("cpuinfo", "%s (%dc/%dt)", ci.model_name.c_str(),
             ci.physical_cores, ci.logical_cpus);

    tmog::CpuFreq cf = tmog::read_cpufreq();
    if (!cf.ok)
        t.warn("cpufreq", "no cpufreq sysfs (vm?)");
    else
        t.ok("cpufreq", "%s/%s, %.2f GHz now", cf.driver.c_str(),
             cf.governor.c_str(), cf.cur_khz_avg / 1e6);

    tmog::VmStat vm = tmog::read_vmstat();
    if (!vm.ok)
        t.fail("vmstat", "/proc/vmstat unreadable");
    else
        t.ok("vmstat", "%llu faults", vm.pgfault);

    tmog::Pressure psi = tmog::read_pressure("memory");
    if (!psi.ok)
        t.warn("pressure", "PSI not available");
    else
        t.ok("pressure", "mem some avg10=%.2f", psi.some.avg10);

    std::vector<tmog::ProcessInfo> procs = tmog::read_all_processes();
    bool self_seen = false;
    for (size_t i = 0; i < procs.size(); ++i)
        if (procs[i].stat.pid == getpid())
            self_seen = true;
    if (procs.size() < 10 || !self_seen)
        t.fail("processes", "enumeration incomplete (or <10 processes)");
    else
        t.ok("processes", "%zu processes, self visible", procs.size());

    tmog::DiskSample disks = tmog::read_diskstats();
    if (!disks.ok || disks.disks.empty())
        t.fail("diskstats", "/proc/diskstats unreadable");
    else
        t.ok("diskstats", "%zu block devices", disks.disks.size());

    std::vector<tmog::BlockDevice> bdevs = tmog::read_block_devices();
    if (bdevs.empty())
        t.warn("block", "/sys/class/block empty");
    else
        t.ok("block", "%zu entries", bdevs.size());

    tmog::NetDevSample net = tmog::read_net_dev();
    if (!net.ok || net.interfaces.empty())
        t.fail("netdev", "/proc/net/dev unreadable");
    else
        t.ok("netdev", "%zu interfaces", net.interfaces.size());

    std::vector<tmog::NetLink> links = tmog::read_net_links();
    if (links.empty())
        t.warn("netlink", "/sys/class/net empty");
    else
        t.ok("netlink", "%zu links", links.size());

    std::vector<tmog::HwmonReading> sensors = tmog::read_hwmon();
    if (sensors.empty())
        t.warn("hwmon", "no sensors (vm?)");
    else
        t.ok("hwmon", "%zu readings", sensors.size());

    // the headline temperature -- compare against btop's CPU reading
    tmog::CpuTemp cpu_temp = tmog::select_cpu_temp(sensors);
    if (!cpu_temp.ok)
        t.warn("cpu temp", "no cpu sensor (falls back to hottest)");
    else
        t.ok("cpu temp", "%.1f C (%s %s)", cpu_temp.value_c,
             cpu_temp.chip.c_str(), cpu_temp.label.c_str());

    tmog::Battery bat = tmog::read_battery();
    if (!bat.present)
        t.warn("battery", "none (desktop)");
    else
        t.ok("battery", "%s %.0f%%", bat.name.c_str(), bat.charge_pct);

    std::vector<tmog::RaplZone> rapl = tmog::read_rapl();
    if (rapl.empty())
        t.warn("rapl", "no readable powercap zones (needs root?)");
    else
        t.ok("rapl", "%zu zones", rapl.size());

    tmog::Nvml nvml;
    tmog::GpuSample gpu = nvml.read();
    if (!gpu.ok)
        t.warn("gpu", "NVML unavailable (no nvidia driver?)");
    else
        t.ok("gpu", "%s, %.0f%% busy, %.0f W", gpu.name.c_str(),
             gpu.busy_pct, gpu.power_w);

    std::vector<tmog::SocketEntry> socks = tmog::read_socket_tables();
    if (socks.empty())
        t.warn("sockets", "no socket table entries");
    else
        t.ok("sockets", "%zu sockets", socks.size());

    std::map<unsigned long long, int> inode_map = tmog::map_socket_inodes();
    if (inode_map.empty())
        t.warn("inode-map", "no mappable fds (container?)");
    else
        t.ok("inode-map", "%zu socket fds mapped", inode_map.size());

    tmog::SystemInfo si = tmog::read_system_info();
    if (!si.ok || si.kernel.empty())
        t.fail("sysinfo", "uname failed");
    else
        t.ok("sysinfo", "%s %s, %s", si.kernel.c_str(), si.arch.c_str(),
             si.distro.c_str());

    if (t.hard_fails == 0) {
        std::printf("self-test PASSED\n");
        return 0;
    }
    std::printf("self-test FAILED: %d collector(s)\n", t.hard_fails);
    return 1;
}

} // namespace

int main(int argc, char** argv) {
    bool smoke = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0) {
            std::printf("evildojo-tmog %s\n", kVersion);
            return 0;
        }
        if (std::strcmp(argv[i], "--self-test") == 0)
            return self_test();
        if (std::strcmp(argv[i], "--snapshot") == 0)
            return snapshot();
        if (std::strcmp(argv[i], "--smoke-gui") == 0) {
            smoke = true;
            continue;
        }
        std::fprintf(stderr, "usage: evildojo-tmog "
                             "[--version|--self-test|--snapshot|--smoke-gui]\n");
        return 2;
    }
    return tmog_gui::run(argc, argv, smoke);
}
