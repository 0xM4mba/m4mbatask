#include "harness.h"

#include "core/pressure.h"
#include "core/vmstat.h"

namespace {

void test_vmstat() {
    tmog::VmStat v = tmog::parse_vmstat(
        "nr_free_pages 123456\n"
        "pgpgin 5000\n"
        "pgpgout 6000\n"
        "pswpin 10\n"
        "pswpout 20\n"
        "pgfault 999999\n"
        "pgmajfault 777\n"
        "oom_kill 3\n");
    CHECK(v.ok);
    CHECK(v.pgpgin == 5000ULL);
    CHECK(v.pgpgout == 6000ULL);
    CHECK(v.pswpin == 10ULL);
    CHECK(v.pswpout == 20ULL);
    CHECK(v.pgfault == 999999ULL);
    CHECK(v.pgmajfault == 777ULL);
    CHECK(v.oom_kill == 3ULL);

    // old kernel without oom_kill: still ok, field stays 0
    tmog::VmStat old_v = tmog::parse_vmstat("pgfault 42\n");
    CHECK(old_v.ok);
    CHECK(old_v.oom_kill == 0ULL);

    CHECK(!tmog::parse_vmstat("").ok);
    CHECK(!tmog::parse_vmstat("unrelated 1\nkeys 2\n").ok);
}

void test_pressure() {
    tmog::Pressure p = tmog::parse_pressure(
        "some avg10=0.12 avg60=0.34 avg300=0.56 total=123456\n"
        "full avg10=0.01 avg60=0.02 avg300=0.03 total=654\n");
    CHECK(p.ok);
    CHECK(p.some.ok);
    CHECK(near_eq(p.some.avg10, 0.12));
    CHECK(near_eq(p.some.avg60, 0.34));
    CHECK(near_eq(p.some.avg300, 0.56));
    CHECK(p.some.total_us == 123456ULL);
    CHECK(p.full.ok);
    CHECK(near_eq(p.full.avg300, 0.03));
    CHECK(p.full.total_us == 654ULL);

    // /proc/pressure/cpu on older kernels: only the "some" line
    tmog::Pressure cpu = tmog::parse_pressure(
        "some avg10=1.00 avg60=2.00 avg300=3.00 total=1\n");
    CHECK(cpu.ok);
    CHECK(!cpu.full.ok);

    CHECK(!tmog::parse_pressure("").ok);
    CHECK(!tmog::parse_pressure("bogus line\n").ok);
}

} // namespace

void run_tests_vmstat_pressure() {
    test_vmstat();
    test_pressure();
}
