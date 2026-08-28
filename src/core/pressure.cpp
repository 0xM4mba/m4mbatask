#include "core/pressure.h"

#include "core/fileio.h"

#include <cstdio>
#include <sstream>

namespace tmog {

Pressure parse_pressure(const std::string& text) {
    Pressure p;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        char kind[8];
        PressureLine pl;
        if (std::sscanf(line.c_str(),
                        "%7s avg10=%lf avg60=%lf avg300=%lf total=%llu",
                        kind, &pl.avg10, &pl.avg60, &pl.avg300,
                        &pl.total_us) != 5)
            continue;
        pl.ok = true;
        if (std::string(kind) == "some")
            p.some = pl;
        else if (std::string(kind) == "full")
            p.full = pl;
    }
    p.ok = p.some.ok;
    return p;
}

Pressure read_pressure(const std::string& resource) {
    std::string text;
    if (!read_file("/proc/pressure/" + resource, text))
        return Pressure();
    return parse_pressure(text);
}

} // namespace tmog
