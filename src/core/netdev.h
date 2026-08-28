#ifndef EVILDOJO_TMOG_CORE_NETDEV_H
#define EVILDOJO_TMOG_CORE_NETDEV_H

#include <string>
#include <vector>

namespace tmog {

// One interface line of /proc/net/dev (cumulative counters).
struct NetDevCounters {
    std::string name;
    unsigned long long rx_bytes, rx_packets, rx_errs, rx_drop;
    unsigned long long tx_bytes, tx_packets, tx_errs, tx_drop;

    NetDevCounters()
        : rx_bytes(0), rx_packets(0), rx_errs(0), rx_drop(0), tx_bytes(0),
          tx_packets(0), tx_errs(0), tx_drop(0) {}
};

struct NetDevSample {
    bool ok;
    std::vector<NetDevCounters> interfaces;

    NetDevSample() : ok(false) {}
};

NetDevSample parse_net_dev(const std::string& text);
NetDevSample read_net_dev();

// Bytes/sec between two cumulative readings; 0 on wrap/reset (cur < prev)
// or a non-positive interval.
double rate_bps(unsigned long long prev, unsigned long long cur,
                double interval_s);

// Link identity from /sys/class/net (root parameterized for tests).
struct NetLink {
    std::string name;
    std::string operstate;  // "up", "down", "unknown"
    std::string address;    // MAC
    std::string kind;       // "loopback", "wifi", "ethernet"
    long long speed_mbps;   // -1 when the driver won't say (down, wifi)
    long long mtu;

    NetLink() : speed_mbps(-1), mtu(0) {}
};

std::vector<NetLink> read_net_links(const std::string& root = "/sys/class/net");

} // namespace tmog

#endif
