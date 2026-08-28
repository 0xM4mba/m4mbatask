#include "gui/sampler.h"

namespace tmog_gui {

Sampler::Sampler(QObject* parent)
    : QObject(parent), cpu_total_pct(0),
      cpu_total_history(kHistoryLen), mem_history(kHistoryLen),
      has_prev_(false) {
    cpuinfo = tmog::read_cpuinfo();
    connect(&timer_, &QTimer::timeout, this, &Sampler::tick);
}

void Sampler::start(int interval_ms) {
    tick(); // establish the baseline immediately, not one interval later
    timer_.start(interval_ms);
}

void Sampler::tick() {
    tmog::CpuSample cur = tmog::read_proc_stat();
    std::vector<tmog::ProcessInfo> procs = tmog::read_all_processes();
    mem = tmog::read_meminfo();
    arc = tmog::read_arcstats();
    tmog::apply_zfs_arc(mem, arc);
    load = tmog::read_loadavg();
    uptime = tmog::read_uptime();
    cpufreq = tmog::read_cpufreq();

    if (core_histories.empty() && !cur.cpus.empty()) {
        core_histories.reserve(cur.cpus.size());
        for (size_t i = 0; i < cur.cpus.size(); ++i)
            core_histories.push_back(tmog::History(kHistoryLen));
    }

    if (has_prev_ && cur.ok && cpu_prev_.ok) {
        cpu_total_pct = tmog::cpu_percent(cpu_prev_.aggregate, cur.aggregate);
        cpu_total_history.push(cpu_total_pct);

        size_t n = cur.cpus.size() < cpu_prev_.cpus.size()
                       ? cur.cpus.size()
                       : cpu_prev_.cpus.size();
        core_pcts.assign(core_histories.size(), 0.0);
        for (size_t i = 0; i < n && i < core_histories.size(); ++i) {
            core_pcts[i] = tmog::cpu_percent(cpu_prev_.cpus[i], cur.cpus[i]);
            core_histories[i].push(core_pcts[i]);
        }

        unsigned long long jiffies_delta =
            cur.aggregate.total() - cpu_prev_.aggregate.total();
        rows = tmog::make_rows(procs_prev_, procs, jiffies_delta);
    }

    if (mem.ok)
        mem_history.push(tmog::mem_used_pct(mem));

    cpu_prev_ = cur;
    procs_prev_.swap(procs);
    has_prev_ = true;
    emit sampled();
}

} // namespace tmog_gui
