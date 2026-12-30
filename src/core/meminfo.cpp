#include "core/meminfo.h"

#include "core/fileio.h"

#include <cstdio>
#include <cstring>
#include <sstream>

namespace tmog {

namespace {

bool field(const std::string& line, const char* key, unsigned long long& out) {
    size_t klen = std::strlen(key);
    if (line.compare(0, klen, key) != 0)
        return false;
    return std::sscanf(line.c_str() + klen, " %llu", &out) == 1;
}

} // namespace

MemInfo parse_meminfo(const std::string& text) {
    MemInfo m;
    std::istringstream in(text);
    std::string line;
    bool have_total = false;
    while (std::getline(in, line)) {
        if (field(line, "MemTotal:", m.total_kib)) {
            have_total = true;
        } else if (field(line, "MemAvailable:", m.available_kib)) {
            m.has_available = true;
        } else if (field(line, "MemFree:", m.free_kib)
                   || field(line, "Buffers:", m.buffers_kib)
                   || field(line, "Cached:", m.cached_kib)
                   || field(line, "SwapTotal:", m.swap_total_kib)
                   || field(line, "SwapFree:", m.swap_free_kib)) {
            // value stored by field()
        }
    }
    if (!have_total)
        return MemInfo();
    if (!m.has_available)
        m.available_kib = m.free_kib + m.buffers_kib + m.cached_kib;
    m.ok = true;
    return m;
}

MemInfo read_meminfo() {
    std::string text;
    if (!read_file("/proc/meminfo", text))
        return MemInfo();
    return parse_meminfo(text);
}

unsigned long long mem_used_kib(const MemInfo& m) {
    return m.available_kib <= m.total_kib ? m.total_kib - m.available_kib : 0;
}

double mem_used_pct(const MemInfo& m) {
    if (m.total_kib == 0)
        return 0.0;
    return 100.0 * static_cast<double>(mem_used_kib(m))
                 / static_cast<double>(m.total_kib);
}

MemComposition mem_composition(const MemInfo& raw, unsigned long long arc_kib) {
    MemComposition c;
    if (!raw.ok)
        return c;
    c.ok = true;
    c.free_kib = raw.free_kib;
    c.buffers_kib = raw.buffers_kib;
    c.cached_kib = raw.cached_kib;
    unsigned long long accounted =
        raw.free_kib + raw.buffers_kib + raw.cached_kib;
    unsigned long long used_raw =
        raw.total_kib > accounted ? raw.total_kib - accounted : 0;
    c.arc_kib = arc_kib < used_raw ? arc_kib : used_raw;
    c.used_kib = used_raw - c.arc_kib;
    return c;
}

} // namespace tmog
