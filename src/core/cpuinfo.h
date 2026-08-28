#ifndef EVILDOJO_TMOG_CORE_CPUINFO_H
#define EVILDOJO_TMOG_CORE_CPUINFO_H

#include <string>

namespace tmog {

// Topology and identity from /proc/cpuinfo (x86 layout; degrades to
// sockets=1, physical=logical when "physical id"/"core id" are absent).
struct CpuInfo {
    bool ok;
    std::string model_name;
    int logical_cpus;
    int physical_cores;
    int sockets;
    double mhz_avg; // average of "cpu MHz" lines, 0 when absent

    CpuInfo()
        : ok(false), logical_cpus(0), physical_cores(0), sockets(0),
          mhz_avg(0) {}
};

CpuInfo parse_cpuinfo(const std::string& text);
CpuInfo read_cpuinfo();

// cpufreq view over /sys/devices/system/cpu (root is a parameter so tests
// can point at a fixture tree). Frequencies in kHz as sysfs reports them.
struct CpuFreq {
    bool ok;                     // at least one cpuN/cpufreq directory found
    unsigned long long base_khz; // 0 when the driver does not expose it
    unsigned long long min_khz, max_khz;
    unsigned long long cur_khz_avg; // mean of scaling_cur_freq across cpus
    std::string governor, driver;

    CpuFreq() : ok(false), base_khz(0), min_khz(0), max_khz(0), cur_khz_avg(0) {}
};

CpuFreq read_cpufreq(const std::string& cpu_root = "/sys/devices/system/cpu");

} // namespace tmog

#endif
