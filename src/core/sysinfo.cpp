#include "core/sysinfo.h"

#include "core/fileio.h"

#include <cstdio>
#include <sstream>

#include <sys/utsname.h>

namespace tmog {

namespace {

std::string unquote(const std::string& s) {
    std::string t = trim(s);
    if (t.size() >= 2 && (t[0] == '"' || t[0] == '\'') &&
        t[t.size() - 1] == t[0])
        return t.substr(1, t.size() - 2);
    return t;
}

std::string field_after(const std::string& line, const char* key) {
    size_t klen = std::string(key).size();
    if (line.compare(0, klen, key) != 0)
        return std::string();
    return unquote(line.substr(klen));
}

} // namespace

std::string parse_os_release_pretty_name(const std::string& text) {
    std::istringstream in(text);
    std::string line, name;
    while (std::getline(in, line)) {
        std::string v = field_after(line, "PRETTY_NAME=");
        if (!v.empty())
            return v;
        if (name.empty())
            name = field_after(line, "NAME=");
    }
    return name;
}

unsigned long long parse_btime(const std::string& proc_stat_text) {
    std::istringstream in(proc_stat_text);
    std::string line;
    while (std::getline(in, line)) {
        unsigned long long btime;
        if (std::sscanf(line.c_str(), "btime %llu", &btime) == 1)
            return btime;
    }
    return 0;
}

SystemInfo read_system_info() {
    SystemInfo si;
    utsname u;
    if (uname(&u) != 0)
        return si;
    si.kernel = u.release;
    si.arch = u.machine;
    si.hostname = u.nodename;

    std::string text;
    if (read_file("/etc/os-release", text) ||
        read_file("/usr/lib/os-release", text))
        si.distro = parse_os_release_pretty_name(text);

    if (read_file("/proc/stat", text))
        si.boot_time_epoch = parse_btime(text);

    si.ok = true;
    return si;
}

} // namespace tmog
