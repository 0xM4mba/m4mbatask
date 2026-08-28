#include "harness.h"
#include "fixture_fs.h"

#include "core/battery.h"
#include "core/rapl.h"

namespace {

void test_battery_energy_variant() {
    FixtureFS fs;
    fs.add("AC/type", "Mains\n"); // must be skipped
    fs.add("BAT0/type", "Battery\n");
    fs.add("BAT0/status", "Discharging\n");
    fs.add("BAT0/capacity", "85\n");
    fs.add("BAT0/cycle_count", "42\n");
    fs.add("BAT0/energy_now", "50000000\n");  // uWh
    fs.add("BAT0/energy_full", "60000000\n");
    fs.add("BAT0/power_now", "10000000\n");   // 10 W

    tmog::Battery b = tmog::read_battery(fs.root());
    CHECK(b.present);
    CHECK(b.name == "BAT0");
    CHECK(b.status == "Discharging");
    CHECK(near_eq(b.charge_pct, 85.0));
    CHECK(b.cycle_count == 42);
    CHECK(near_eq(b.power_w, 10.0));
    // 50 Wh at 10 W -> 5 h
    CHECK(near_eq(b.time_remaining_s, 5.0 * 3600.0));
}

void test_battery_charge_variant() {
    // Older ACPI exposes charge/current instead of energy/power, and no
    // capacity file.
    FixtureFS fs;
    fs.add("BAT1/type", "Battery\n");
    fs.add("BAT1/status", "Discharging\n");
    fs.add("BAT1/charge_now", "3000000\n");    // uAh
    fs.add("BAT1/charge_full", "4000000\n");
    fs.add("BAT1/current_now", "1500000\n");   // uA
    fs.add("BAT1/voltage_now", "12000000\n");  // uV

    tmog::Battery b = tmog::read_battery(fs.root());
    CHECK(b.present);
    CHECK(near_eq(b.charge_pct, 75.0));
    CHECK(near_eq(b.power_w, 18.0)); // 1.5 A * 12 V
    CHECK(near_eq(b.time_remaining_s, 2.0 * 3600.0)); // 3 Ah / 1.5 A
    CHECK(b.cycle_count == -1); // not exposed
}

void test_battery_absent() {
    FixtureFS fs;
    fs.add("AC/type", "Mains\n");
    tmog::Battery b = tmog::read_battery(fs.root());
    CHECK(!b.present);
}

void test_rapl_zones() {
    FixtureFS fs;
    fs.add("intel-rapl:0/name", "package-0\n");
    fs.add("intel-rapl:0/energy_uj", "1000000\n");
    fs.add("intel-rapl:0/max_energy_range_uj", "262143328850\n");
    fs.add("intel-rapl:0:0/name", "core\n");
    fs.add("intel-rapl:0:0/energy_uj", "500000\n");
    fs.add("intel-rapl-mmio:0/name", "package-0\n"); // no energy: skipped

    std::vector<tmog::RaplZone> zones = tmog::read_rapl(fs.root());
    CHECK(zones.size() == 2);
    CHECK(zones[0].id == "intel-rapl:0");
    CHECK(zones[0].name == "package-0");
    CHECK(zones[0].energy_uj == 1000000ULL);
    CHECK(zones[0].max_energy_range_uj == 262143328850ULL);
    CHECK(zones[1].name == "core");
}

void test_rapl_watts() {
    tmog::RaplZone prev, cur;
    prev.energy_uj = 1000000;
    prev.max_energy_range_uj = 262143328850ULL;
    cur = prev;
    cur.energy_uj = 3000000; // +2 J over 2 s -> 1 W
    CHECK(near_eq(tmog::rapl_watts(prev, cur, 2.0), 1.0));
    CHECK(near_eq(tmog::rapl_watts(prev, cur, 0.0), 0.0));

    // wraparound: 990 -> 10 with range 1000 means 20 uJ consumed
    tmog::RaplZone p2, c2;
    p2.energy_uj = 990;
    p2.max_energy_range_uj = 1000;
    c2 = p2;
    c2.energy_uj = 10;
    CHECK(near_eq(tmog::rapl_watts(p2, c2, 1.0), 20.0 / 1e6));

    // wrap with unknown range: refuse to guess
    p2.max_energy_range_uj = 0;
    CHECK(near_eq(tmog::rapl_watts(p2, c2, 1.0), 0.0));
}

} // namespace

void run_tests_battery_rapl() {
    test_battery_energy_variant();
    test_battery_charge_variant();
    test_battery_absent();
    test_rapl_zones();
    test_rapl_watts();
}
