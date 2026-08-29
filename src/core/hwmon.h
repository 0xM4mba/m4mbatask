#ifndef EVILDOJO_TMOG_CORE_HWMON_H
#define EVILDOJO_TMOG_CORE_HWMON_H

#include <string>
#include <vector>

namespace tmog {

// One sensor reading from /sys/class/hwmon/hwmonN.
struct HwmonReading {
    std::string chip;   // hwmonN/name ("k10temp", "nvme", ...)
    std::string sensor; // "temp1", "fan2", "in0"
    std::string label;  // tempN_label when present, else chip:sensor
    char kind;          // 't' degC, 'f' rpm, 'v' volts
    double value;

    HwmonReading() : kind('?'), value(0) {}
};

// Unreadable inputs (ENODATA, faulted sensors) are skipped, not errors.
// Root is parameterized so tests can point at a fixture tree.
std::vector<HwmonReading> read_hwmon(
    const std::string& root = "/sys/class/hwmon");

// The CPU temperature a task manager should headline. "Hottest sensor"
// is the wrong answer on a desktop -- an NVMe drive usually wins that
// race by 30 degrees -- so pick the package sensor the way btop and
// lm-sensors do.
struct CpuTemp {
    bool ok;
    double value_c;
    std::string chip;   // "coretemp", "k10temp", ...
    std::string sensor; // "temp1"
    std::string label;  // "Package id 0", "Tctl", ...

    CpuTemp() : ok(false), value_c(0) {}
};

// Preference order: coretemp "Package id N" (lowest N), AMD Tctl, AMD
// Tdie, any other k10temp/zenpower sensor, an ARM cpu_thermal zone, the
// hottest coretemp "Core N", then acpitz. ok=false when the box exposes
// no CPU-ish sensor at all -- the caller decides what to fall back to.
CpuTemp select_cpu_temp(const std::vector<HwmonReading>& readings);

} // namespace tmog

#endif
