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

} // namespace

void run_tests_hwmon() { test_hwmon_tree(); }
