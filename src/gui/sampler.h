#ifndef EVILDOJO_TMOG_GUI_SAMPLER_H
#define EVILDOJO_TMOG_GUI_SAMPLER_H

#include "core/arcstats.h"
#include "core/cpuinfo.h"
#include "core/diskstats.h"
#include "core/gpu.h"
#include "core/history.h"
#include "core/hwmon.h"
#include "core/loadavg.h"
#include "core/meminfo.h"
#include "core/netdev.h"
#include "core/pressure.h"
#include "core/process.h"
#include "core/process_table.h"
#include "core/proc_stat.h"
#include "core/sysinfo.h"

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>

#include <vector>

namespace tmog_gui {

// Owns the timer, the previous samples, and the graph histories. Pages
// read its public state after every sampled() emission. Device lists
// (disks, nets) are fixed at the first tick -- hotplug needs a restart
// for now (PLAN.md).
class Sampler : public QObject {
    Q_OBJECT

public:
    static const int kHistoryLen = 120; // seconds of graph at 1 Hz

    struct DiskLive {
        std::string name;
        QString title; // "nvme0n1 — Samsung SSD 980 · ssd · 476.9 GiB"
        tmog::History read_history, write_history;
        tmog::RateTracker read_rt, write_rt, busy_rt;
        double read_bps, write_bps, util_pct;

        DiskLive()
            : read_history(kHistoryLen), write_history(kHistoryLen),
              read_bps(0), write_bps(0), util_pct(0) {}
    };

    struct NetLive {
        std::string name;
        tmog::History rx_history, tx_history;
        tmog::RateTracker rx_rt, tx_rt;
        double rx_bps, tx_bps;
        unsigned long long rx_total, tx_total;
        tmog::NetLink link; // refreshed every tick

        NetLive()
            : rx_history(kHistoryLen), tx_history(kHistoryLen), rx_bps(0),
              tx_bps(0), rx_total(0), tx_total(0) {}
    };

    explicit Sampler(QObject* parent = 0);

    void start(int interval_ms);
    // Live cadence change; rate math uses real elapsed time, so any
    // interval yields correct per-second figures.
    void set_interval(int interval_ms) { timer_.setInterval(interval_ms); }

    // Static facts (read once).
    tmog::CpuInfo cpuinfo;
    tmog::SystemInfo sysinfo;

    // Refreshed every tick. mem already has reclaimable ZFS ARC folded
    // into available/cached (arc keeps the raw numbers for display).
    tmog::CpuFreq cpufreq;
    tmog::ArcStats arc;
    tmog::MemInfo mem;
    tmog::MemComposition mem_comp; // from the raw meminfo, ARC carved out
    tmog::Pressure psi_mem;
    tmog::LoadAvg load;
    tmog::Uptime uptime;
    double cpu_total_pct;
    double cpu_kernel_pct; // system+irq+softirq share (Summary overview)
    tmog::GpuSample gpu;   // ok=false without the nvidia driver
    std::vector<double> core_pcts;
    std::vector<tmog::ProcessRow> rows; // empty until the second tick
    std::vector<tmog::HwmonReading> sensors;
    double hottest_c;         // any sensor, usually an NVMe drive
    tmog::CpuTemp cpu_temp;   // the headline temperature (package sensor)

    // Histories/live devices are allocated on the first tick and never
    // reallocated, so widgets may hold pointers into them.
    tmog::History cpu_total_history;
    tmog::History kernel_history;
    tmog::History mem_history;
    tmog::History hottest_history;
    tmog::History cpu_temp_history; // falls back to hottest_c when the
                                    // box has no CPU sensor
    std::vector<tmog::History> core_histories;
    std::vector<DiskLive> disks;
    std::vector<NetLive> nets;

signals:
    void sampled();

private slots:
    void tick();

private:
    void init_devices(const tmog::DiskSample& ds,
                      const tmog::NetDevSample& ns);

    QTimer timer_;
    QElapsedTimer elapsed_;
    tmog::Nvml nvml_;
    bool has_prev_;
    tmog::CpuSample cpu_prev_;
    std::vector<tmog::ProcessInfo> procs_prev_;
};

} // namespace tmog_gui

#endif
