#include "core/hwmon.h"

#include "core/fileio.h"

#include <cstdlib>
#include <cstring>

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

bool starts_with(const std::string& s, const char* prefix) {
    size_t n = std::strlen(prefix);
    return s.size() >= n && s.compare(0, n, prefix) == 0;
}

bool is_amd_chip(const std::string& chip) {
    // zenpower/zenpower3 are the out-of-tree replacements for k10temp
    return chip == "k10temp" || starts_with(chip, "zenpower");
}

// Lower tier wins; -1 means "not a CPU sensor". See select_cpu_temp().
int cpu_tier(const HwmonReading& r) {
    if (r.kind != 't')
        return -1;
    if (r.chip == "coretemp")
        return starts_with(r.label, "Package id") ? 0 : 5;
    if (is_amd_chip(r.chip)) {
        if (r.label == "Tctl")
            return 1;
        if (r.label == "Tdie")
            return 2;
        return 3; // Tccd1, or an unlabeled k10temp on older kernels
    }
    if (starts_with(r.chip, "cpu")) // ARM: cpu_thermal, cpu-thermal
        return 4;
    if (r.chip == "acpitz") // crude, but it is the CPU-adjacent one
        return 6;
    return -1;
}

// Tie-break within a tier, higher wins. Packages sort by id so a dual
// socket box headlines "Package id 0"; everything else takes the
// hottest reading (the busiest core, the hottest die).
double tie_score(const HwmonReading& r, int tier) {
    if (tier != 0)
        return r.value;
    size_t sp = r.label.rfind(' ');
    long id = 999; // "Package id" with no number sorts behind real ones
    if (sp != std::string::npos) {
        const char* start = r.label.c_str() + sp + 1;
        char* end = 0;
        long parsed = std::strtol(start, &end, 10);
        if (end != start)
            id = parsed;
    }
    return -static_cast<double>(id);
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

CpuTemp select_cpu_temp(const std::vector<HwmonReading>& readings) {
    CpuTemp best;
    int best_tier = 0;
    double best_score = 0;
    for (size_t i = 0; i < readings.size(); ++i) {
        int tier = cpu_tier(readings[i]);
        if (tier < 0)
            continue;
        double score = tie_score(readings[i], tier);
        if (best.ok && (tier > best_tier ||
                        (tier == best_tier && score <= best_score)))
            continue;
        best.ok = true;
        best.value_c = readings[i].value;
        best.chip = readings[i].chip;
        best.sensor = readings[i].sensor;
        best.label = readings[i].label;
        best_tier = tier;
        best_score = score;
    }
    return best;
}

} // namespace tmog
