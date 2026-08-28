#ifndef EVILDOJO_TMOG_GUI_SAMPLER_H
#define EVILDOJO_TMOG_GUI_SAMPLER_H

#include "core/arcstats.h"
#include "core/cpuinfo.h"
#include "core/history.h"
#include "core/loadavg.h"
#include "core/meminfo.h"
#include "core/process.h"
#include "core/process_table.h"
#include "core/proc_stat.h"

#include <QObject>
#include <QTimer>

#include <vector>

namespace tmog_gui {

// Owns the timer, the previous samples, and the graph histories. Pages
// read its public state after every sampled() emission.
class Sampler : public QObject {
    Q_OBJECT

public:
    static const int kHistoryLen = 120; // seconds of graph at 1 Hz

    explicit Sampler(QObject* parent = 0);

    void start(int interval_ms);

    // Static facts (read once).
    tmog::CpuInfo cpuinfo;

    // Refreshed every tick. mem already has reclaimable ZFS ARC folded
    // into available/cached (arc keeps the raw numbers for display).
    tmog::CpuFreq cpufreq;
    tmog::ArcStats arc;
    tmog::MemInfo mem;
    tmog::LoadAvg load;
    tmog::Uptime uptime;
    double cpu_total_pct;
    std::vector<double> core_pcts;
    std::vector<tmog::ProcessRow> rows; // empty until the second tick

    // Histories are allocated on the first tick and never reallocated, so
    // widgets may hold pointers to them.
    tmog::History cpu_total_history;
    tmog::History mem_history;
    std::vector<tmog::History> core_histories;

signals:
    void sampled();

private slots:
    void tick();

private:
    QTimer timer_;
    bool has_prev_;
    tmog::CpuSample cpu_prev_;
    std::vector<tmog::ProcessInfo> procs_prev_;
};

} // namespace tmog_gui

#endif
