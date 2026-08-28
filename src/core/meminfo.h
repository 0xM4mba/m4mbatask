#ifndef EVILDOJO_TMOG_CORE_MEMINFO_H
#define EVILDOJO_TMOG_CORE_MEMINFO_H

#include <string>

namespace tmog {

// Values from /proc/meminfo, all in KiB as the kernel reports them.
struct MemInfo {
    bool ok;
    bool has_available; // MemAvailable: present (kernel >= 3.14)
    unsigned long long total_kib, free_kib, available_kib, buffers_kib,
        cached_kib, swap_total_kib, swap_free_kib;

    MemInfo()
        : ok(false), has_available(false), total_kib(0), free_kib(0),
          available_kib(0), buffers_kib(0), cached_kib(0), swap_total_kib(0),
          swap_free_kib(0) {}
};

// Pure parser over the text of /proc/meminfo. ok=false when MemTotal is
// absent. When MemAvailable is absent, available_kib falls back to
// free + buffers + cached.
MemInfo parse_meminfo(const std::string& text);

// Live read of /proc/meminfo.
MemInfo read_meminfo();

// "In use" = total - available, the same definition modern tools use.
unsigned long long mem_used_kib(const MemInfo& m);
double mem_used_pct(const MemInfo& m); // [0,100], 0.0 when total is 0

} // namespace tmog

#endif
