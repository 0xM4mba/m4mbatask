#ifndef EVILDOJO_TMOG_CORE_PROC_STAT_H
#define EVILDOJO_TMOG_CORE_PROC_STAT_H

#include <string>
#include <vector>

namespace tmog {

// One "cpu" line from /proc/stat, in jiffies. guest/guest_nice are omitted:
// the kernel already folds them into user/nice.
struct CpuTimes {
    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;

    CpuTimes()
        : user(0), nice(0), system(0), idle(0), iowait(0), irq(0),
          softirq(0), steal(0) {}

    unsigned long long total() const;
    unsigned long long busy() const; // total() minus idle and iowait
};

struct CpuSample {
    bool ok;
    CpuTimes aggregate;         // the "cpu " summary line
    std::vector<CpuTimes> cpus; // cpu0..cpuN in file order

    CpuSample() : ok(false) {}
};

// Pure parser over the text of /proc/stat. ok=false when no aggregate
// "cpu " line is present.
CpuSample parse_proc_stat(const std::string& text);

// Live read of /proc/stat.
CpuSample read_proc_stat();

// Busy percentage [0,100] between two readings of the same cpu.
// 0.0 when time has not advanced (guards the first sample and div-by-zero).
double cpu_percent(const CpuTimes& prev, const CpuTimes& cur);

// Kernel share [0,100] of the same interval: system + irq + softirq.
// Same zero-delta and backwards guards as cpu_percent.
double cpu_kernel_percent(const CpuTimes& prev, const CpuTimes& cur);

} // namespace tmog

#endif
