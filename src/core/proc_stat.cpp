#include "core/proc_stat.h"

#include "core/fileio.h"

#include <cctype>
#include <cstdio>
#include <sstream>

namespace tmog {

unsigned long long CpuTimes::total() const {
    return user + nice + system + idle + iowait + irq + softirq + steal;
}

unsigned long long CpuTimes::busy() const {
    return total() - idle - iowait;
}

CpuSample parse_proc_stat(const std::string& text) {
    CpuSample sample;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (line.compare(0, 3, "cpu") != 0)
            continue;
        // "cpu " is the aggregate; "cpuN" is one logical processor.
        bool is_aggregate = line.size() > 3 && !std::isdigit(
            static_cast<unsigned char>(line[3]));
        size_t sp = line.find_first_of(" \t");
        if (sp == std::string::npos)
            continue;
        CpuTimes t;
        int n = std::sscanf(line.c_str() + sp,
                            " %llu %llu %llu %llu %llu %llu %llu %llu",
                            &t.user, &t.nice, &t.system, &t.idle,
                            &t.iowait, &t.irq, &t.softirq, &t.steal);
        // Pre-2.6.11 kernels lack iowait..steal; accept the first four.
        if (n < 4)
            continue;
        if (is_aggregate) {
            sample.aggregate = t;
            sample.ok = true;
        } else {
            sample.cpus.push_back(t);
        }
    }
    return sample;
}

CpuSample read_proc_stat() {
    std::string text;
    if (!read_file("/proc/stat", text))
        return CpuSample();
    return parse_proc_stat(text);
}

double cpu_percent(const CpuTimes& prev, const CpuTimes& cur) {
    unsigned long long prev_total = prev.total(), cur_total = cur.total();
    if (cur_total <= prev_total)
        return 0.0;
    unsigned long long prev_busy = prev.busy(), cur_busy = cur.busy();
    unsigned long long busy_delta = cur_busy > prev_busy ? cur_busy - prev_busy : 0;
    return 100.0 * static_cast<double>(busy_delta)
                 / static_cast<double>(cur_total - prev_total);
}

double cpu_kernel_percent(const CpuTimes& prev, const CpuTimes& cur) {
    unsigned long long prev_total = prev.total(), cur_total = cur.total();
    if (cur_total <= prev_total)
        return 0.0;
    unsigned long long prev_k = prev.system + prev.irq + prev.softirq;
    unsigned long long cur_k = cur.system + cur.irq + cur.softirq;
    unsigned long long k_delta = cur_k > prev_k ? cur_k - prev_k : 0;
    return 100.0 * static_cast<double>(k_delta)
                 / static_cast<double>(cur_total - prev_total);
}

} // namespace tmog
