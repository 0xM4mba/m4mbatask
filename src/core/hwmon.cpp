#include "core/hwmon.h"

#include "core/fileio.h"

#include <cstdlib>

namespace tmog {

namespace {

// "temp1_input" -> sensor "temp1", kind 't'. Empty sensor when not one of
// the three families we render.
std::string sensor_of(const std::string& file, char& kind) {
    size_t us = file.rfind("_input");
    if (us == std::string::npos || us + 6 != file.size())
        return std::string();
    std::string base = file.substr(0, us);
    if (base.compare(0, 4, "temp") == 0)
        kind = 't';
    else if (base.compare(0, 3, "fan") == 0)
        kind = 'f';
    else if (base.compare(0, 2, "in") == 0)
        kind = 'v';
    else
        return std::string();
    return base;
}

} // namespace

std::vector<HwmonReading> read_hwmon(const std::string& root) {
    std::vector<HwmonReading> readings;
    std::vector<std::string> chips = list_dir(root);
    for (size_t i = 0; i < chips.size(); ++i) {
        std::string base = root + "/" + chips[i];
        std::string chip;
        if (!read_file_trim(base + "/name", chip) || chip.empty())
            chip = chips[i];

        std::vector<std::string> files = list_dir(base);
        for (size_t j = 0; j < files.size(); ++j) {
            char kind = '?';
            std::string sensor = sensor_of(files[j], kind);
            if (sensor.empty())
                continue;
            long long raw;
            if (!read_ll_file(base + "/" + files[j], raw))
                continue; // faulted sensor: skip silently
            HwmonReading r;
            r.chip = chip;
            r.sensor = sensor;
            r.kind = kind;
            // temps are millidegrees, voltages millivolts, fans plain rpm
            r.value = kind == 'f' ? static_cast<double>(raw) : raw / 1000.0;
            if (!read_file_trim(base + "/" + sensor + "_label", r.label) ||
                r.label.empty())
                r.label = chip + ":" + sensor;
            readings.push_back(r);
        }
    }
    return readings;
}

} // namespace tmog
