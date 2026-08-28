#ifndef EVILDOJO_TMOG_CORE_VMSTAT_H
#define EVILDOJO_TMOG_CORE_VMSTAT_H

#include <string>

namespace tmog {

// The /proc/vmstat counters the memory page cares about (cumulative).
struct VmStat {
    bool ok;
    unsigned long long pgpgin, pgpgout;   // KiB paged in/out (despite name)
    unsigned long long pswpin, pswpout;   // swap pages in/out
    unsigned long long pgfault, pgmajfault;
    unsigned long long oom_kill;          // absent on old kernels -> 0

    VmStat()
        : ok(false), pgpgin(0), pgpgout(0), pswpin(0), pswpout(0),
          pgfault(0), pgmajfault(0), oom_kill(0) {}
};

VmStat parse_vmstat(const std::string& text);
VmStat read_vmstat();

} // namespace tmog

#endif
