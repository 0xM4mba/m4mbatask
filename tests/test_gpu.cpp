#include "harness.h"

#include "fixture_fs.h"

#include "core/gpu.h"
#include "core/proc_stat.h"

namespace {

void test_parse_information() {
    tmog::NvidiaInfo info = tmog::parse_nvidia_information(
        "Model: \t NVIDIA GeForce RTX 3060\n"
        "IRQ:   \t 196\n"
        "GPU UUID: \t GPU-23282597\n");
    CHECK(info.ok);
    CHECK(info.model == "NVIDIA GeForce RTX 3060");

    CHECK(!tmog::parse_nvidia_information("").ok);
    CHECK(!tmog::parse_nvidia_information("IRQ: 196\n").ok);
    CHECK(!tmog::parse_nvidia_information("Model:\n").ok); // empty value
}

void test_read_info_fixture() {
    FixtureFS fx;
    fx.add("gpus/0000:01:00.0/information",
           "Model: \t NVIDIA GeForce RTX 3060\nIRQ: 196\n");
    tmog::NvidiaInfo info = tmog::read_nvidia_info(fx.root() + "/gpus");
    CHECK(info.ok);
    CHECK(info.model == "NVIDIA GeForce RTX 3060");

    CHECK(!tmog::read_nvidia_info(fx.root() + "/absent").ok);
}

void test_nvml_live() {
    // Environment-dependent: only invariants are asserted. Absent
    // library -> !ok is the correct answer, not a failure.
    tmog::Nvml nvml;
    tmog::GpuSample s = nvml.read();
    if (s.ok) {
        CHECK(s.busy_pct >= 0.0 && s.busy_pct <= 100.0);
        CHECK(s.vram_pct >= 0.0 && s.vram_pct <= 100.0);
        CHECK(!s.name.empty());
    } else {
        CHECK(s.busy_pct == 0.0 && s.power_w == 0.0);
    }
    // a second read through the cached handle must not crash
    tmog::GpuSample again = nvml.read();
    CHECK(again.ok == s.ok);
}

void test_kernel_percent() {
    tmog::CpuTimes prev, cur;
    prev.user = 100;
    prev.system = 50;
    prev.irq = 10;
    prev.softirq = 5;
    prev.idle = 835;
    cur = prev;
    cur.user += 100;    // +100 user
    cur.system += 60;   // +60 kernel
    cur.irq += 20;      // +20
    cur.softirq += 20;  // +20
    cur.idle += 800;    // total delta = 1000, kernel delta = 100
    CHECK(near_eq(tmog::cpu_kernel_percent(prev, cur), 10.0));
    // zero-delta and backwards guards
    CHECK(near_eq(tmog::cpu_kernel_percent(prev, prev), 0.0));
    CHECK(near_eq(tmog::cpu_kernel_percent(cur, prev), 0.0));
}

} // namespace

void run_tests_gpu() {
    test_parse_information();
    test_read_info_fixture();
    test_nvml_live();
    test_kernel_percent();
}
