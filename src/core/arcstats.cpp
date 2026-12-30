#include "core/arcstats.h"

#include "core/fileio.h"

#include <cstdio>
#include <cstring>
#include <sstream>

namespace tmog {

ArcStats parse_arcstats(const std::string& text) {
    ArcStats a;
    std::istringstream in(text);
    std::string line;
    bool have_size = false;
    while (std::getline(in, line)) {
        char name[64];
        unsigned long long value;
        // rows are "name  type  data"; the leading kstat header line and
        // the column header fail this scan and fall through
        if (std::sscanf(line.c_str(), "%63s %*u %llu", name, &value) != 2)
            continue;
        if (!std::strcmp(name, "size")) {
            a.size_bytes = value;
            have_size = true;
        } else if (!std::strcmp(name, "c_min")) {
            a.c_min_bytes = value;
        }
    }
    a.ok = have_size;
    return a.ok ? a : ArcStats();
}

ArcStats read_arcstats() {
    std::string text;
    if (!read_file("/proc/spl/kstat/zfs/arcstats", text))
        return ArcStats(); // no ZFS on this box
    return parse_arcstats(text);
}

void apply_zfs_arc(MemInfo& m, const ArcStats& a) {
    if (!m.ok || !a.ok)
        return;
    unsigned long long reclaimable =
        a.size_bytes > a.c_min_bytes ? a.size_bytes - a.c_min_bytes : 0;
    unsigned long long kib = reclaimable / 1024;
    m.available_kib += kib;
    if (m.available_kib > m.total_kib)
        m.available_kib = m.total_kib;
    m.cached_kib += kib;
}

} // namespace tmog
