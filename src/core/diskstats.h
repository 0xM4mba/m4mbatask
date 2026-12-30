#ifndef EVILDOJO_TMOG_CORE_DISKSTATS_H
#define EVILDOJO_TMOG_CORE_DISKSTATS_H

#include <string>
#include <vector>

namespace tmog {

// One /proc/diskstats line. Sector counts are always 512-byte units there,
// independent of the device's real sector size.
struct DiskStat {
    std::string name;
    int major, minor;
    unsigned long long reads, sectors_read, ms_reading;
    unsigned long long writes, sectors_written, ms_writing;
    unsigned long long io_in_progress, ms_io;

    DiskStat()
        : major(0), minor(0), reads(0), sectors_read(0), ms_reading(0),
          writes(0), sectors_written(0), ms_writing(0), io_in_progress(0),
          ms_io(0) {}
};

struct DiskSample {
    bool ok;
    std::vector<DiskStat> disks;

    DiskSample() : ok(false) {}
};

DiskSample parse_diskstats(const std::string& text);
DiskSample read_diskstats();

struct DiskRates {
    double read_bps, write_bps;
    double util_pct; // busy time share of the interval, clamped to 100

    DiskRates() : read_bps(0), write_bps(0), util_pct(0) {}
};

// Counter-wrap or reordered devices (cur < prev) yield zeros, not garbage.
DiskRates disk_rates(const DiskStat& prev, const DiskStat& cur,
                     double interval_s);

// Identity/attributes from /sys/class/block (root parameterized for tests).
struct BlockDevice {
    std::string name;
    bool is_partition;        // has a "partition" attribute file
    int rotational;           // 1 hdd, 0 ssd/nvme, -1 unknown (partitions)
    std::string model;        // empty when the device has none (dm, loop)
    std::string scheduler;    // active one, brackets stripped
    unsigned long long size_bytes;

    BlockDevice() : is_partition(false), rotational(-1), size_bytes(0) {}
};

std::vector<BlockDevice> read_block_devices(
    const std::string& root = "/sys/class/block");

} // namespace tmog

#endif
