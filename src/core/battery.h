#ifndef EVILDOJO_TMOG_CORE_BATTERY_H
#define EVILDOJO_TMOG_CORE_BATTERY_H

#include <string>

namespace tmog {

// First /sys/class/power_supply entry of type "Battery". present=false on
// desktops; that is a normal state, not an error.
struct Battery {
    bool present;
    std::string name;      // "BAT0"
    std::string status;    // "Charging", "Discharging", "Full", ...
    double charge_pct;
    double power_w;            // draw/charge rate; 0 when unknown
    long long cycle_count;     // -1 when not exposed
    double time_remaining_s;   // discharge estimate; 0 when unknown

    Battery()
        : present(false), charge_pct(0), power_w(0), cycle_count(-1),
          time_remaining_s(0) {}
};

Battery read_battery(const std::string& root = "/sys/class/power_supply");

} // namespace tmog

#endif
