#ifndef EVILDOJO_TMOG_CORE_PRESSURE_H
#define EVILDOJO_TMOG_CORE_PRESSURE_H

#include <string>

namespace tmog {

// One PSI line: "some avg10=0.00 avg60=0.00 avg300=0.00 total=12345"
struct PressureLine {
    bool ok;
    double avg10, avg60, avg300; // percentages
    unsigned long long total_us; // cumulative stalled time

    PressureLine() : ok(false), avg10(0), avg60(0), avg300(0), total_us(0) {}
};

// /proc/pressure/{cpu,memory,io}. "full" is absent for cpu on older
// kernels; its ok flag stays false then.
struct Pressure {
    bool ok; // at least the "some" line parsed
    PressureLine some, full;

    Pressure() : ok(false) {}
};

Pressure parse_pressure(const std::string& text);
// resource is "memory", "cpu", or "io". Absent file (CONFIG_PSI off or
// psi=0 boot arg) -> ok=false; callers treat that as "not available".
Pressure read_pressure(const std::string& resource);

} // namespace tmog

#endif
