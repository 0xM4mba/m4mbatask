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

void test_drm_gpu_fixture() {
    CHECK(tmog::drm_vendor_name("0x1002\n") == "AMD");
    CHECK(tmog::drm_vendor_name("0x8086") == "Intel");
    CHECK(tmog::drm_vendor_name("0x10de") == "NVIDIA");
    CHECK(tmog::drm_vendor_name("0x9999") == "GPU");

    FixtureFS fx;
    fx.add("drm/card0/device/vendor", "0x1002\n");
    fx.add("drm/card0/device/device", "0x73df\n");
    fx.add("drm/card0/device/gpu_busy_percent", "42\n");
    fx.add("drm/card0/device/mem_info_vram_used", "2147483648\n");
    fx.add("drm/card0/device/mem_info_vram_total", "8589934592\n");
    fx.add("drm/card0/device/hwmon/hwmon3/temp1_input", "63000\n");
    fx.add("drm/card0/device/hwmon/hwmon3/power1_average", "125000000\n");
    fx.add("drm/card0/device/hwmon/hwmon3/power1_cap", "200000000\n");
    fx.add("drm/card0/device/hwmon/hwmon3/freq1_input", "1850000000\n");
    // non-card entries must be skipped
    fx.add("drm/card0-DP-1/status", "connected\n");
    fx.add("drm/renderD128/dev", "226:128\n");

    std::vector<tmog::DrmGpuInfo> gpus =
        tmog::discover_drm_gpus(fx.root() + "/drm");
    CHECK(gpus.size() == 1);
    CHECK(gpus[0].card == "card0");
    CHECK(gpus[0].name == "AMD Graphics (card0 · 0x73df)");

    tmog::GpuSample s = tmog::read_drm_gpu(gpus[0]);
    CHECK(s.ok);
    CHECK(s.source == "DRM");
    CHECK(near_eq(s.busy_pct, 42.0));
    CHECK(near_eq(s.vram_pct, 25.0));
    CHECK(near_eq(s.vram_used_mb, 2048.0));
    CHECK(near_eq(s.vram_total_mb, 8192.0));
    CHECK(near_eq(s.temp_c, 63.0));
    CHECK(near_eq(s.power_w, 125.0));
    CHECK(near_eq(s.power_limit_w, 200.0));
    CHECK(s.clock_mhz == 1850);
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
    test_drm_gpu_fixture();
    test_kernel_percent();
}
