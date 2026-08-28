#include "core/loadavg.h"

#include "core/fileio.h"

#include <cstdio>

namespace tmog {

LoadAvg parse_loadavg(const std::string& text) {
    LoadAvg l;
    int n = std::sscanf(text.c_str(), "%lf %lf %lf %ld/%ld %ld",
                        &l.one, &l.five, &l.fifteen,
                        &l.runnable, &l.total_tasks, &l.last_pid);
    l.ok = n == 6;
    return l.ok ? l : LoadAvg();
}

LoadAvg read_loadavg() {
    std::string text;
    if (!read_file("/proc/loadavg", text))
        return LoadAvg();
    return parse_loadavg(text);
}

Uptime parse_uptime(const std::string& text) {
    Uptime u;
    u.ok = std::sscanf(text.c_str(), "%lf %lf", &u.uptime_s, &u.idle_s) == 2;
    return u.ok ? u : Uptime();
}

Uptime read_uptime() {
    std::string text;
    if (!read_file("/proc/uptime", text))
        return Uptime();
    return parse_uptime(text);
}

} // namespace tmog
