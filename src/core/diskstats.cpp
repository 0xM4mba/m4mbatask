#include "core/diskstats.h"

#include "core/fileio.h"

#include <cstdio>
#include <sstream>

namespace tmog {

DiskSample parse_diskstats(const std::string& text) {
    DiskSample sample;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        DiskStat d;
        char name[64];
        unsigned long long reads_merged, writes_merged, weighted_ms;
        // 14 base fields; newer kernels append discard/flush fields that
        // sscanf simply ignores.
        int n = std::sscanf(line.c_str(),
                            "%d %d %63s %llu %llu %llu %llu %llu %llu %llu"
                            " %llu %llu %llu %llu",
                            &d.major, &d.minor, name, &d.reads, &reads_merged,
                            &d.sectors_read, &d.ms_reading, &d.writes,
                            &writes_merged, &d.sectors_written, &d.ms_writing,
                            &d.io_in_progress, &d.ms_io, &weighted_ms);
        if (n < 13) // ms_io is field 13 of the numerics; require through it
            continue;
        d.name = name;
        sample.disks.push_back(d);
        sample.ok = true;
    }
    return sample;
}

DiskSample read_diskstats() {
    std::string text;
    if (!read_file("/proc/diskstats", text))
        return DiskSample();
    return parse_diskstats(text);
}

DiskRates disk_rates(const DiskStat& prev, const DiskStat& cur,
                     double interval_s) {
    DiskRates r;
    if (interval_s <= 0)
        return r;
    if (cur.sectors_read >= prev.sectors_read)
        r.read_bps = (cur.sectors_read - prev.sectors_read) * 512.0
                     / interval_s;
    if (cur.sectors_written >= prev.sectors_written)
        r.write_bps = (cur.sectors_written - prev.sectors_written) * 512.0
                      / interval_s;
    if (cur.ms_io >= prev.ms_io) {
        r.util_pct = (cur.ms_io - prev.ms_io) / (interval_s * 1000.0) * 100.0;
        if (r.util_pct > 100.0)
            r.util_pct = 100.0;
    }
    return r;
}

std::vector<BlockDevice> read_block_devices(const std::string& root) {
    std::vector<BlockDevice> devices;
    std::vector<std::string> names = list_dir(root);
    for (size_t i = 0; i < names.size(); ++i) {
        BlockDevice dev;
        dev.name = names[i];
        std::string base = root + "/" + names[i];
        dev.is_partition = path_exists(base + "/partition");

        unsigned long long sectors;
        if (read_ull_file(base + "/size", sectors))
            dev.size_bytes = sectors * 512ULL;

        long long rot;
        if (read_ll_file(base + "/queue/rotational", rot))
            dev.rotational = static_cast<int>(rot);

        read_file_trim(base + "/device/model", dev.model);

        std::string sched;
        if (read_file_trim(base + "/queue/scheduler", sched)) {
            // "none [mq-deadline] kyber" -> the bracketed token
            size_t a = sched.find('[');
            size_t b = sched.find(']');
            if (a != std::string::npos && b != std::string::npos && b > a)
                dev.scheduler = sched.substr(a + 1, b - a - 1);
            else
                dev.scheduler = sched;
        }
        devices.push_back(dev);
    }
    return devices;
}

} // namespace tmog
