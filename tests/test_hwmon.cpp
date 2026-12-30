#include "harness.h"
#include "fixture_fs.h"

#include "core/hwmon.h"

namespace {

void test_hwmon_tree() {
    FixtureFS fs;
    fs.add("hwmon0/name", "k10temp\n");
    fs.add("hwmon0/temp1_input", "45500\n"); // millidegrees
    fs.add("hwmon0/temp1_label", "Tctl\n");
    fs.add("hwmon0/temp2_input", "42000\n"); // no label -> fallback
    fs.add("hwmon1/name", "nct6775\n");
    fs.add("hwmon1/fan1_input", "1200\n");  // rpm, unscaled
    fs.add("hwmon1/in0_input", "1350\n");   // millivolts
    fs.add("hwmon1/pwm1", "128\n");         // not an _input: ignored
    fs.add("hwmon2/temp1_input", "junk\n"); // unreadable value: skipped
    // hwmon2 has no name file -> chip falls back to dir name

    std::vector<tmog::HwmonReading> r = tmog::read_hwmon(fs.root());
    CHECK(r.size() == 4);
    // hwmon0 first (sorted), files sorted within
    CHECK(r[0].chip == "k10temp");
    CHECK(r[0].sensor == "temp1");
    CHECK(r[0].label == "Tctl");
    CHECK(r[0].kind == 't');
    CHECK(near_eq(r[0].value, 45.5));
    CHECK(r[1].sensor == "temp2");
    CHECK(r[1].label == "k10temp:temp2"); // fallback label
    CHECK(near_eq(r[1].value, 42.0));
    CHECK(r[2].chip == "nct6775");
    CHECK(r[2].kind == 'f');
    CHECK(near_eq(r[2].value, 1200.0)); // fans unscaled
    CHECK(r[3].kind == 'v');
    CHECK(near_eq(r[3].value, 1.35)); // millivolts -> volts

    FixtureFS empty;
    CHECK(tmog::read_hwmon(empty.root()).empty());
}

tmog::HwmonReading temp(const char* chip, const char* label, double c,
                        const char* sensor = "temp1") {
    tmog::HwmonReading r;
    r.chip = chip;
    r.sensor = sensor;
    r.label = label;
    r.kind = 't';
    r.value = c;
    return r;
}

// The headline CPU temperature is the package sensor, never the hottest
// sensor -- on this box an NVMe drive runs 30 deg above the CPU.
void test_select_cpu_temp() {
    std::vector<tmog::HwmonReading> intel;
    intel.push_back(temp("acpitz", "acpitz:temp1", 27.8));
    intel.push_back(temp("nvme", "Composite", 45.8));
    intel.push_back(temp("nvme", "Sensor 1", 65.8, "temp2"));
    intel.push_back(temp("coretemp", "Package id 0", 36.0));
    intel.push_back(temp("coretemp", "Core 0", 35.0, "temp2"));
    intel.push_back(temp("coretemp", "Core 5", 34.0, "temp7"));
    tmog::CpuTemp t = tmog::select_cpu_temp(intel);
    CHECK(t.ok);
    CHECK(t.chip == "coretemp");
    CHECK(t.label == "Package id 0");
    CHECK(t.sensor == "temp1");
    CHECK(near_eq(t.value_c, 36.0)); // not the 65.8 the nvme reports

    // dual socket: lowest package id wins even when the other is hotter
    std::vector<tmog::HwmonReading> dual;
    dual.push_back(temp("coretemp", "Package id 1", 70.0));
    dual.push_back(temp("coretemp", "Package id 0", 40.0));
    CHECK(near_eq(tmog::select_cpu_temp(dual).value_c, 40.0));

    // AMD: Tctl beats a hotter Tccd, and Tdie stands in when Tctl is gone
    std::vector<tmog::HwmonReading> amd;
    amd.push_back(temp("k10temp", "Tctl", 52.0));
    amd.push_back(temp("k10temp", "Tdie", 48.0, "temp2"));
    amd.push_back(temp("k10temp", "Tccd1", 60.0, "temp3"));
    tmog::CpuTemp a = tmog::select_cpu_temp(amd);
    CHECK(a.label == "Tctl");
    CHECK(near_eq(a.value_c, 52.0));
    amd.erase(amd.begin());
    CHECK(tmog::select_cpu_temp(amd).label == "Tdie");

    // unlabeled k10temp (old kernels) still outranks a hotter drive
    std::vector<tmog::HwmonReading> old_amd;
    old_amd.push_back(temp("nvme", "Composite", 60.0));
    old_amd.push_back(temp("k10temp", "k10temp:temp1", 44.0));
    CHECK(tmog::select_cpu_temp(old_amd).chip == "k10temp");

    // no package sensor: hottest core, not hottest sensor
    std::vector<tmog::HwmonReading> cores;
    cores.push_back(temp("nvme", "Composite", 66.0));
    cores.push_back(temp("coretemp", "Core 0", 41.0));
    cores.push_back(temp("coretemp", "Core 1", 47.0, "temp3"));
    tmog::CpuTemp c = tmog::select_cpu_temp(cores);
    CHECK(c.label == "Core 1");
    CHECK(near_eq(c.value_c, 47.0));

    // ARM boards expose a cpu_thermal chip instead of coretemp
    std::vector<tmog::HwmonReading> arm;
    arm.push_back(temp("nvme", "Composite", 60.0));
    arm.push_back(temp("cpu_thermal", "cpu_thermal:temp1", 55.0));
    CHECK(tmog::select_cpu_temp(arm).chip == "cpu_thermal");

    // acpitz is the last resort, and it beats a hotter drive
    std::vector<tmog::HwmonReading> acpi;
    acpi.push_back(temp("nvme", "Composite", 60.0));
    acpi.push_back(temp("acpitz", "acpitz:temp1", 40.0));
    tmog::CpuTemp z = tmog::select_cpu_temp(acpi);
    CHECK(z.chip == "acpitz");
    CHECK(near_eq(z.value_c, 40.0));

    // nothing CPU-ish: caller falls back on its own
    std::vector<tmog::HwmonReading> drives_only;
    drives_only.push_back(temp("nvme", "Composite", 60.0));
    CHECK(!tmog::select_cpu_temp(drives_only).ok);
    CHECK(!tmog::select_cpu_temp(std::vector<tmog::HwmonReading>()).ok);

    // fans and voltages on a CPU chip are not temperatures
    std::vector<tmog::HwmonReading> fans;
    tmog::HwmonReading fan = temp("coretemp", "cpu fan", 1200.0, "fan1");
    fan.kind = 'f';
    fans.push_back(fan);
    CHECK(!tmog::select_cpu_temp(fans).ok);
}

// The live box must answer with a CPU sensor, or with nothing at all --
// never with the drive that happens to be hottest.
void test_select_cpu_temp_live() {
    tmog::CpuTemp t = tmog::select_cpu_temp(tmog::read_hwmon());
    if (!t.ok)
        return; // vm or sensorless box: nothing to assert
    CHECK(t.chip != "nvme");
    CHECK(t.value_c > 0.0 && t.value_c < 150.0);
}

} // namespace

void run_tests_hwmon() {
    test_hwmon_tree();
    test_select_cpu_temp();
    test_select_cpu_temp_live();
}
