#include "core/netdev.h"

#include "core/fileio.h"

#include <cstdio>
#include <sstream>

namespace tmog {

NetDevSample parse_net_dev(const std::string& text) {
    NetDevSample sample;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        size_t colon = line.find(':');
        if (colon == std::string::npos || line.find('|') != std::string::npos)
            continue; // header lines carry '|'
        NetDevCounters c;
        c.name = trim(line.substr(0, colon));
        unsigned long long fifo, frame, compressed, multicast;
        unsigned long long tx_fifo, collisions, carrier, tx_compressed;
        int n = std::sscanf(line.c_str() + colon + 1,
                            "%llu %llu %llu %llu %llu %llu %llu %llu"
                            " %llu %llu %llu %llu %llu %llu %llu %llu",
                            &c.rx_bytes, &c.rx_packets, &c.rx_errs, &c.rx_drop,
                            &fifo, &frame, &compressed, &multicast,
                            &c.tx_bytes, &c.tx_packets, &c.tx_errs, &c.tx_drop,
                            &tx_fifo, &collisions, &carrier, &tx_compressed);
        if (n != 16 || c.name.empty())
            continue;
        sample.interfaces.push_back(c);
        sample.ok = true;
    }
    return sample;
}

NetDevSample read_net_dev() {
    std::string text;
    if (!read_file("/proc/net/dev", text))
        return NetDevSample();
    return parse_net_dev(text);
}

double rate_bps(unsigned long long prev, unsigned long long cur,
                double interval_s) {
    if (interval_s <= 0 || cur < prev)
        return 0.0;
    return static_cast<double>(cur - prev) / interval_s;
}

std::vector<NetLink> read_net_links(const std::string& root) {
    std::vector<NetLink> links;
    std::vector<std::string> names = list_dir(root);
    for (size_t i = 0; i < names.size(); ++i) {
        NetLink l;
        l.name = names[i];
        std::string base = root + "/" + names[i];
        read_file_trim(base + "/operstate", l.operstate);
        read_file_trim(base + "/address", l.address);
        read_ll_file(base + "/mtu", l.mtu);
        // reading "speed" fails with EINVAL on down/virtual links; the
        // helper returns false and the -1 sentinel stands.
        read_ll_file(base + "/speed", l.speed_mbps);
        if (l.name == "lo")
            l.kind = "loopback";
        else if (path_exists(base + "/wireless"))
            l.kind = "wifi";
        else
            l.kind = "ethernet";
        links.push_back(l);
    }
    return links;
}

} // namespace tmog
