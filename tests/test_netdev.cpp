#include "harness.h"
#include "fixture_fs.h"

#include "core/netdev.h"

namespace {

void test_parse() {
    tmog::NetDevSample s = tmog::parse_net_dev(
        "Inter-|   Receive                                                "
        "|  Transmit\n"
        " face |bytes    packets errs drop fifo frame compressed multicast"
        "|bytes    packets errs drop fifo colls carrier compressed\n"
        "    lo: 1234567    9876    0    0    0     0          0         0"
        "  1234567    9876    0    0    0     0       0          0\n"
        "  eth0: 987654321 654321    1    2    0     0          0        10"
        " 123456789 111111    3    4    0     0       0          0\n");
    CHECK(s.ok);
    CHECK(s.interfaces.size() == 2);
    CHECK(s.interfaces[0].name == "lo");
    CHECK(s.interfaces[0].rx_bytes == 1234567ULL);
    CHECK(s.interfaces[1].name == "eth0");
    CHECK(s.interfaces[1].rx_bytes == 987654321ULL);
    CHECK(s.interfaces[1].rx_errs == 1ULL);
    CHECK(s.interfaces[1].rx_drop == 2ULL);
    CHECK(s.interfaces[1].tx_bytes == 123456789ULL);
    CHECK(s.interfaces[1].tx_errs == 3ULL);

    CHECK(!tmog::parse_net_dev("").ok);
}

void test_rate() {
    CHECK(near_eq(tmog::rate_bps(1000, 2000, 2.0), 500.0));
    CHECK(near_eq(tmog::rate_bps(2000, 1000, 2.0), 0.0)); // wrap guard
    CHECK(near_eq(tmog::rate_bps(1000, 2000, 0.0), 0.0)); // bad interval
}

void test_links() {
    FixtureFS fs;
    fs.add("lo/operstate", "unknown\n");
    fs.add("lo/mtu", "65536\n");
    fs.add("lo/address", "00:00:00:00:00:00\n");
    fs.add("eth0/operstate", "up\n");
    fs.add("eth0/mtu", "1500\n");
    fs.add("eth0/address", "aa:bb:cc:dd:ee:ff\n");
    fs.add("eth0/speed", "1000\n");
    fs.add("wlan0/operstate", "up\n");
    fs.add("wlan0/mtu", "1500\n");
    fs.add("wlan0/address", "11:22:33:44:55:66\n");
    fs.add_dir("wlan0/wireless"); // marks it wifi; no speed file

    std::vector<tmog::NetLink> links = tmog::read_net_links(fs.root());
    CHECK(links.size() == 3); // sorted: eth0, lo, wlan0
    CHECK(links[0].name == "eth0");
    CHECK(links[0].kind == "ethernet");
    CHECK(links[0].operstate == "up");
    CHECK(links[0].speed_mbps == 1000);
    CHECK(links[0].mtu == 1500);
    CHECK(links[0].address == "aa:bb:cc:dd:ee:ff");
    CHECK(links[1].name == "lo");
    CHECK(links[1].kind == "loopback");
    CHECK(links[2].name == "wlan0");
    CHECK(links[2].kind == "wifi");
    CHECK(links[2].speed_mbps == -1); // driver won't say
}

} // namespace

void run_tests_netdev() {
    test_parse();
    test_rate();
    test_links();
}
