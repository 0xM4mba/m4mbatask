#include "harness.h"

#include "core/loadavg.h"

namespace {

void test_loadavg() {
    tmog::LoadAvg l = tmog::parse_loadavg("0.52 0.58 0.59 2/1345 67890\n");
    CHECK(l.ok);
    CHECK(near_eq(l.one, 0.52));
    CHECK(near_eq(l.five, 0.58));
    CHECK(near_eq(l.fifteen, 0.59));
    CHECK(l.runnable == 2);
    CHECK(l.total_tasks == 1345);
    CHECK(l.last_pid == 67890);

    CHECK(!tmog::parse_loadavg("").ok);
    CHECK(!tmog::parse_loadavg("garbage here\n").ok);
    CHECK(!tmog::parse_loadavg("0.1 0.2 0.3\n").ok); // truncated
}

void test_uptime() {
    tmog::Uptime u = tmog::parse_uptime("12345.67 98765.43\n");
    CHECK(u.ok);
    CHECK(near_eq(u.uptime_s, 12345.67));
    CHECK(near_eq(u.idle_s, 98765.43));

    CHECK(!tmog::parse_uptime("").ok);
    CHECK(!tmog::parse_uptime("nope\n").ok);
}

} // namespace

void run_tests_loadavg() {
    test_loadavg();
    test_uptime();
}
