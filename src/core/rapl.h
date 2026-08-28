#ifndef EVILDOJO_TMOG_CORE_RAPL_H
#define EVILDOJO_TMOG_CORE_RAPL_H

#include <string>
#include <vector>

namespace tmog {

// One /sys/class/powercap zone with a readable energy counter. Note the
// kernel makes energy_uj root-only (0400) on many systems; zones we cannot
// read are simply absent from the result.
struct RaplZone {
    std::string id;   // directory name, e.g. "intel-rapl:0"
    std::string name; // zone name file, e.g. "package-0", "core", "dram"
    unsigned long long energy_uj;
    unsigned long long max_energy_range_uj; // 0 when not exposed

    RaplZone() : energy_uj(0), max_energy_range_uj(0) {}
};

std::vector<RaplZone> read_rapl(const std::string& root = "/sys/class/powercap");

// Average watts between two readings of the same zone, handling the
// counter wrapping at max_energy_range_uj. 0 on bad interval.
double rapl_watts(const RaplZone& prev, const RaplZone& cur, double interval_s);

} // namespace tmog

#endif
