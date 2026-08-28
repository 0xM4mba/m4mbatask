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

} // namespace

void run_tests_meminfo() {
    test_parse();
    test_no_available_fallback();
    test_rejects_garbage();
}
