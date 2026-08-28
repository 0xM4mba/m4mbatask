#ifndef EVILDOJO_TMOG_CORE_SYSINFO_H
#define EVILDOJO_TMOG_CORE_SYSINFO_H

#include <string>

namespace tmog {

struct SystemInfo {
    bool ok;
    std::string kernel;   // "6.1.0-50-amd64"
    std::string arch;     // "x86_64"
    std::string hostname;
    std::string distro;   // os-release PRETTY_NAME
    unsigned long long boot_time_epoch; // /proc/stat btime

    SystemInfo() : ok(false), boot_time_epoch(0) {}
};

// PRETTY_NAME with quotes stripped; falls back to NAME; "" when neither.
std::string parse_os_release_pretty_name(const std::string& text);

// The btime line of /proc/stat; 0 when absent.
unsigned long long parse_btime(const std::string& proc_stat_text);

SystemInfo read_system_info();

} // namespace tmog

#endif
