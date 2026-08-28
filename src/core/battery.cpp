#include "core/battery.h"

#include "core/fileio.h"

namespace tmog {

Battery read_battery(const std::string& root) {
    std::vector<std::string> entries = list_dir(root);
    for (size_t i = 0; i < entries.size(); ++i) {
        std::string base = root + "/" + entries[i];
        std::string type;
        if (!read_file_trim(base + "/type", type) || type != "Battery")
            continue;

        Battery b;
        b.present = true;
        b.name = entries[i];
        read_file_trim(base + "/status", b.status);
        read_ll_file(base + "/cycle_count", b.cycle_count);

        long long capacity;
        unsigned long long energy_now = 0, energy_full = 0; // uWh
        unsigned long long charge_now = 0, charge_full = 0; // uAh
        unsigned long long power_uw = 0, current_ua = 0, voltage_uv = 0;
        bool has_energy = read_ull_file(base + "/energy_now", energy_now) &&
                          read_ull_file(base + "/energy_full", energy_full);
        bool has_charge = read_ull_file(base + "/charge_now", charge_now) &&
                          read_ull_file(base + "/charge_full", charge_full);
        read_ull_file(base + "/power_now", power_uw);
        read_ull_file(base + "/current_now", current_ua);
        read_ull_file(base + "/voltage_now", voltage_uv);

        if (read_ll_file(base + "/capacity", capacity))
            b.charge_pct = static_cast<double>(capacity);
        else if (has_energy && energy_full)
            b.charge_pct = 100.0 * energy_now / energy_full;
        else if (has_charge && charge_full)
            b.charge_pct = 100.0 * charge_now / charge_full;

        if (power_uw)
            b.power_w = power_uw / 1e6;
        else if (current_ua && voltage_uv)
            b.power_w = (static_cast<double>(current_ua) * voltage_uv) / 1e12;

        // Remaining time only makes sense while discharging: uWh over uW
        // (or uAh over uA) is hours.
        if (b.status == "Discharging") {
            if (has_energy && power_uw)
                b.time_remaining_s =
                    static_cast<double>(energy_now) / power_uw * 3600.0;
            else if (has_charge && current_ua)
                b.time_remaining_s =
                    static_cast<double>(charge_now) / current_ua * 3600.0;
        }
        return b;
    }
    return Battery();
}

} // namespace tmog
