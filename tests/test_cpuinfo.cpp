#include "harness.h"
#include "fixture_fs.h"

#include "core/cpuinfo.h"

#include <string>

namespace {

// 1 socket, 2 cores, 2 threads each = 4 logical; core ids repeat across
// the hyperthread siblings and must be deduplicated.
std::string x86_block(int processor, int phys, int core, double mhz) {
    char buf[256];
    std::snprintf(buf, sizeof buf,
                  "processor\t: %d\n"
                  "model name\t: Fake CPU 9000X\n"
                  "cpu MHz\t\t: %.3f\n"
                  "physical id\t: %d\n"
                  "core id\t\t: %d\n\n",
                  processor, mhz, phys, core);
    return buf;
}

void test_cpuinfo_topology() {
    std::string text;
    text += x86_block(0, 0, 0, 3000.0);
    text += x86_block(1, 0, 1, 3200.0);
    text += x86_block(2, 0, 0, 3400.0); // HT sibling of cpu0
    text += x86_block(3, 0, 1, 3400.0); // HT sibling of cpu1
    tmog::CpuInfo info = tmog::parse_cpuinfo(text);
    CHECK(info.ok);
    CHECK(info.model_name == "Fake CPU 9000X");
    CHECK(info.logical_cpus == 4);
    CHECK(info.physical_cores == 2);
    CHECK(info.sockets == 1);
    CHECK(near_eq(info.mhz_avg, 3250.0));
}

void test_cpuinfo_two_sockets() {
    std::string text;
    text += x86_block(0, 0, 0, 2000.0);
    text += x86_block(1, 1, 0, 2000.0); // same core id, other socket
    tmog::CpuInfo info = tmog::parse_cpuinfo(text);
    CHECK(info.sockets == 2);
    CHECK(info.physical_cores == 2);
}

void test_cpuinfo_minimal_arm_style() {
    // No physical/core ids, no model name: degrade sanely.
    tmog::CpuInfo info =
        tmog::parse_cpuinfo("processor\t: 0\n\nprocessor\t: 1\n\n");
    CHECK(info.ok);
    CHECK(info.logical_cpus == 2);
    CHECK(info.physical_cores == 2);
    CHECK(info.sockets == 1);
    CHECK(info.model_name.empty());

    CHECK(!tmog::parse_cpuinfo("").ok);
}

void test_cpufreq_fixture_tree() {
    FixtureFS fs;
    fs.add("cpu0/cpufreq/scaling_cur_freq", "3500000\n");
    fs.add("cpu0/cpufreq/base_frequency", "3400000\n");
    fs.add("cpu0/cpufreq/cpuinfo_min_freq", "800000\n");
    fs.add("cpu0/cpufreq/cpuinfo_max_freq", "5000000\n");
    fs.add("cpu0/cpufreq/scaling_governor", "powersave\n");
    fs.add("cpu0/cpufreq/scaling_driver", "intel_pstate\n");
    fs.add("cpu1/cpufreq/scaling_cur_freq", "3700000\n");
    fs.add_dir("cpu2");            // cpu without cpufreq: ignored
    fs.add_dir("cpuidle");         // non-cpu entry: ignored
    fs.add("cpufreq/policy", "x"); // ditto

    tmog::CpuFreq f = tmog::read_cpufreq(fs.root());
    CHECK(f.ok);
    CHECK(f.cur_khz_avg == 3600000ULL); // mean of the two cpus
    CHECK(f.base_khz == 3400000ULL);
    CHECK(f.min_khz == 800000ULL);
    CHECK(f.max_khz == 5000000ULL);
    CHECK(f.governor == "powersave");
    CHECK(f.driver == "intel_pstate");
}

void test_cpufreq_absent() {
    FixtureFS fs;
    fs.add_dir("cpu0"); // exists but no cpufreq dir (vm)
    tmog::CpuFreq f = tmog::read_cpufreq(fs.root());
    CHECK(!f.ok);
}

} // namespace

void run_tests_cpuinfo() {
    test_cpuinfo_topology();
    test_cpuinfo_two_sockets();
    test_cpuinfo_minimal_arm_style();
    test_cpufreq_fixture_tree();
    test_cpufreq_absent();
}
