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

} // namespace tmog

#endif
