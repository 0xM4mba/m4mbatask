#include "harness.h"

#include "core/arcstats.h"

namespace {

void test_parse() {
    tmog::ArcStats a = tmog::parse_arcstats(
        "13 1 0x01 123 33456 8579210418 623872812523\n"
        "name                            type data\n"
        "hits                            4    123456789\n"
        "size                            4    67118414480\n"
        "c_min                           4    4212572672\n"
        "c_max                           4    67401162752\n");
    CHECK(a.ok);
    CHECK(a.size_bytes == 67118414480ULL);
    CHECK(a.c_min_bytes == 4212572672ULL);

    CHECK(!tmog::parse_arcstats("").ok);
    CHECK(!tmog::parse_arcstats("name type data\nhits 4 99\n").ok); // no size
}

void test_apply() {
    tmog::MemInfo m;
    m.ok = true;
    m.total_kib = 1000;
    m.available_kib = 100;
    m.cached_kib = 50;

    tmog::ArcStats a;
    a.ok = true;
    a.size_bytes = 300 * 1024; // 300 KiB
    a.c_min_bytes = 100 * 1024;

    tmog::apply_zfs_arc(m, a);
    CHECK(m.available_kib == 300); // +200 reclaimable
    CHECK(m.cached_kib == 250);

    // clamp: available can never exceed total
    tmog::ArcStats huge;
    huge.ok = true;
    huge.size_bytes = 10000ULL * 1024;
    tmog::apply_zfs_arc(m, huge);
    CHECK(m.available_kib == m.total_kib);

    // shrunk-to-floor ARC contributes nothing
    tmog::MemInfo m2;
    m2.ok = true;
    m2.total_kib = 1000;
    m2.available_kib = 100;
    tmog::ArcStats floor_only;
    floor_only.ok = true;
    floor_only.size_bytes = 50 * 1024;
    floor_only.c_min_bytes = 80 * 1024; // size below c_min
    tmog::apply_zfs_arc(m2, floor_only);
    CHECK(m2.available_kib == 100);

    // no-ops
    tmog::MemInfo m3;
    m3.ok = true;
    m3.total_kib = 1000;
    m3.available_kib = 100;
    tmog::apply_zfs_arc(m3, tmog::ArcStats()); // arc not ok
    CHECK(m3.available_kib == 100);
    tmog::MemInfo not_ok;
    tmog::apply_zfs_arc(not_ok, floor_only); // mem not ok
    CHECK(not_ok.available_kib == 0);
}

} // namespace

void run_tests_arcstats() {
    test_parse();
    test_apply();
}
