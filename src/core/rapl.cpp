#include "core/rapl.h"

#include "core/fileio.h"

namespace tmog {

std::vector<RaplZone> read_rapl(const std::string& root) {
    std::vector<RaplZone> zones;
    std::vector<std::string> entries = list_dir(root);
    for (size_t i = 0; i < entries.size(); ++i) {
        std::string base = root + "/" + entries[i];
        RaplZone z;
        if (!read_ull_file(base + "/energy_uj", z.energy_uj))
            continue; // not an energy zone, or unreadable without root
        z.id = entries[i];
        read_file_trim(base + "/name", z.name);
        read_ull_file(base + "/max_energy_range_uj", z.max_energy_range_uj);
        zones.push_back(z);
    }
    return zones;
}

double rapl_watts(const RaplZone& prev, const RaplZone& cur, double interval_s) {
    if (interval_s <= 0)
        return 0.0;
    unsigned long long delta;
    if (cur.energy_uj >= prev.energy_uj)
        delta = cur.energy_uj - prev.energy_uj;
    else if (prev.max_energy_range_uj > prev.energy_uj)
        delta = cur.energy_uj + (prev.max_energy_range_uj - prev.energy_uj);
    else
        return 0.0; // wrapped with unknown range: no honest answer
    return delta / 1e6 / interval_s;
}

} // namespace tmog
