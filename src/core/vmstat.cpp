#include "core/vmstat.h"

#include "core/fileio.h"

#include <cstdio>
#include <cstring>
#include <sstream>

namespace tmog {

VmStat parse_vmstat(const std::string& text) {
    VmStat v;
    std::istringstream in(text);
    std::string line;
    bool any = false;
    while (std::getline(in, line)) {
        char key[64];
        unsigned long long val;
        if (std::sscanf(line.c_str(), "%63s %llu", key, &val) != 2)
            continue;
        if (!std::strcmp(key, "pgpgin"))
            v.pgpgin = val;
        else if (!std::strcmp(key, "pgpgout"))
            v.pgpgout = val;
        else if (!std::strcmp(key, "pswpin"))
            v.pswpin = val;
        else if (!std::strcmp(key, "pswpout"))
            v.pswpout = val;
        else if (!std::strcmp(key, "pgfault"))
            v.pgfault = val;
        else if (!std::strcmp(key, "pgmajfault"))
            v.pgmajfault = val;
        else if (!std::strcmp(key, "oom_kill"))
            v.oom_kill = val;
        else
            continue;
        any = true;
    }
    v.ok = any;
    return v.ok ? v : VmStat();
}

VmStat read_vmstat() {
    std::string text;
    if (!read_file("/proc/vmstat", text))
        return VmStat();
    return parse_vmstat(text);
}

} // namespace tmog
