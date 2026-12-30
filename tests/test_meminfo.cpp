#include "harness.h"

#include "core/meminfo.h"

namespace {

const char* kFixture =
    "MemTotal:       16309272 kB\n"
    "MemFree:         2000000 kB\n"
    "MemAvailable:    8154636 kB\n"
    "Buffers:          500000 kB\n"
    "Cached:          4000000 kB\n"
    "SwapCached:        10000 kB\n"
    "Active:          6000000 kB\n"
    "SwapTotal:       8000000 kB\n"
    "SwapFree:        6000000 kB\n"
    "Dirty:               100 kB\n";

void test_parse() {
    tmog::MemInfo m = tmog::parse_meminfo(kFixture);
    CHECK(m.ok);
    CHECK(m.has_available);
    CHECK(m.total_kib == 16309272ULL);
    CHECK(m.free_kib == 2000000ULL);
    CHECK(m.available_kib == 8154636ULL);
    CHECK(m.buffers_kib == 500000ULL);
    CHECK(m.cached_kib == 4000000ULL);
    CHECK(m.swap_total_kib == 8000000ULL);
    CHECK(m.swap_free_kib == 6000000ULL);
    // available is exactly half of total -> 50% used
    CHECK(near_eq(tmog::mem_used_pct(m), 50.0));
    CHECK(tmog::mem_used_kib(m) == 16309272ULL - 8154636ULL);
}

void test_no_available_fallback() {
    // Old kernels (< 3.14) have no MemAvailable line.
    tmog::MemInfo m = tmog::parse_meminfo(
        "MemTotal:       1000 kB\n"
        "MemFree:         100 kB\n"
        "Buffers:          50 kB\n"
        "Cached:          250 kB\n");
    CHECK(m.ok);
    CHECK(!m.has_available);
    CHECK(m.available_kib == 100ULL + 50 + 250);
    CHECK(near_eq(tmog::mem_used_pct(m), 60.0));
}

void test_rejects_garbage() {
    CHECK(!tmog::parse_meminfo("").ok);
    CHECK(!tmog::parse_meminfo("MemFree: 100 kB\n").ok); // no MemTotal
    CHECK(near_eq(tmog::mem_used_pct(tmog::MemInfo()), 0.0)); // div0 guard
}

void test_composition() {
    tmog::MemInfo m = tmog::parse_meminfo(kFixture);
    // used_raw = 16309272 - (2000000 + 500000 + 4000000) = 9809272
    tmog::MemComposition c = tmog::mem_composition(m, 6000000ULL);
    CHECK(c.ok);
    CHECK(c.arc_kib == 6000000ULL);
    CHECK(c.used_kib == 9809272ULL - 6000000ULL);
    CHECK(c.cached_kib == 4000000ULL);
    CHECK(c.buffers_kib == 500000ULL);
    CHECK(c.free_kib == 2000000ULL);
    CHECK(c.used_kib + c.arc_kib + c.cached_kib + c.buffers_kib +
              c.free_kib == m.total_kib);

    // no ZFS: whole used share stays "used"
    c = tmog::mem_composition(m, 0);
    CHECK(c.used_kib == 9809272ULL && c.arc_kib == 0);

    // ARC claiming more than the used share clamps, never underflows
    c = tmog::mem_composition(m, m.total_kib * 2);
    CHECK(c.arc_kib == 9809272ULL && c.used_kib == 0);

    // inconsistent snapshot (free+buffers+cached > total): used clamps to 0
    tmog::MemInfo weird = m;
    weird.total_kib = 1000;
    c = tmog::mem_composition(weird, 0);
    CHECK(c.ok && c.used_kib == 0);

    CHECK(!tmog::mem_composition(tmog::MemInfo(), 100).ok);
}

} // namespace

void run_tests_meminfo() {
    test_parse();
    test_no_available_fallback();
    test_rejects_garbage();
    test_composition();
}
