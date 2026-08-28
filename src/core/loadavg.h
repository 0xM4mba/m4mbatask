#ifndef EVILDOJO_TMOG_CORE_LOADAVG_H
#define EVILDOJO_TMOG_CORE_LOADAVG_H

#include <string>

namespace tmog {

// /proc/loadavg: "0.52 0.58 0.59 2/1345 12345"
struct LoadAvg {
    bool ok;
    double one, five, fifteen;
    long runnable, total_tasks; // the "2/1345" pair
    long last_pid;

    LoadAvg()
        : ok(false), one(0), five(0), fifteen(0), runnable(0),
          total_tasks(0), last_pid(0) {}
};

LoadAvg parse_loadavg(const std::string& text);
LoadAvg read_loadavg();

// /proc/uptime: "12345.67 98765.43" (uptime, summed idle across cpus)
struct Uptime {
    bool ok;
    double uptime_s, idle_s;

    Uptime() : ok(false), uptime_s(0), idle_s(0) {}
};

Uptime parse_uptime(const std::string& text);
Uptime read_uptime();

} // namespace tmog

#endif
