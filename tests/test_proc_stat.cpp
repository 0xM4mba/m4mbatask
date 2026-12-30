#include "harness.h"

#include "core/proc_stat.h"

namespace {

const char* kFixture =
    "cpu  10132153 290696 3084719 46828483 16683 0 25195 175 0 0\n"
    "cpu0 5066076 145348 1542359 23414241 8341 0 12597 87 0 0\n"
    "cpu1 5066077 145348 1542360 23414242 8342 0 12598 88 0 0\n"
    "intr 1462898 0 0 0 0\n"
    "ctxt 2364896\n"
    "btime 1756000000\n"
    "processes 12345\n"
    "procs_running 2\n"
    "procs_blocked 0\n"
    "softirq 622371 0 310573 0 103362 0 0 23 0 0 0\n";

void test_parse() {
    tmog::CpuSample s = tmog::parse_proc_stat(kFixture);
    CHECK(s.ok);
    CHECK(s.cpus.size() == 2);
    CHECK(s.aggregate.user == 10132153ULL);
    CHECK(s.aggregate.nice == 290696ULL);
    CHECK(s.aggregate.system == 3084719ULL);
    CHECK(s.aggregate.idle == 46828483ULL);
    CHECK(s.aggregate.iowait == 16683ULL);
    CHECK(s.aggregate.irq == 0ULL);
    CHECK(s.aggregate.softirq == 25195ULL);
    CHECK(s.aggregate.steal == 175ULL);
    CHECK(s.cpus[1].user == 5066077ULL);
    CHECK(s.cpus[1].steal == 88ULL);
    CHECK(s.cpus[0].total() ==
          5066076ULL + 145348 + 1542359 + 23414241 + 8341 + 0 + 12597 + 87);
    CHECK(s.cpus[0].busy() == s.cpus[0].total() - 23414241 - 8341);
}

void test_rejects_garbage() {
    CHECK(!tmog::parse_proc_stat("").ok);
    CHECK(!tmog::parse_proc_stat("hello world\n42\n").ok);
    CHECK(!tmog::parse_proc_stat("cpu0 1 2 3 4 5 6 7 8\n").ok); // no aggregate
    CHECK(!tmog::parse_proc_stat("cpu\n").ok);
}

void test_old_kernel_four_fields() {
    tmog::CpuSample s = tmog::parse_proc_stat("cpu  10 20 30 40\n");
    CHECK(s.ok);
    CHECK(s.aggregate.user == 10ULL);
    CHECK(s.aggregate.idle == 40ULL);
    CHECK(s.aggregate.iowait == 0ULL);
}

void test_cpu_percent() {
    tmog::CpuTimes prev, cur;
    prev.user = 100;
    prev.idle = 100;
    cur.user = 150; // +50 busy
    cur.idle = 150; // +50 idle -> total delta 100
    CHECK(near_eq(tmog::cpu_percent(prev, cur), 50.0));
    CHECK(near_eq(tmog::cpu_percent(prev, prev), 0.0)); // no time elapsed
    CHECK(near_eq(tmog::cpu_percent(cur, prev), 0.0));  // went backwards

    tmog::CpuTimes b0, b1;
    b0.user = 0;
    b1.user = 100;
    CHECK(near_eq(tmog::cpu_percent(b0, b1), 100.0)); // fully busy
}

} // namespace

void run_tests_proc_stat() {
    test_parse();
    test_rejects_garbage();
    test_old_kernel_four_fields();
    test_cpu_percent();
}
