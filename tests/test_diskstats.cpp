#include "harness.h"
#include "fixture_fs.h"

#include "core/diskstats.h"

namespace {

void test_parse() {
    // nvme line has the kernel >= 5.5 field count, sda the classic 14.
    tmog::DiskSample s = tmog::parse_diskstats(
        " 259       0 nvme0n1 12735 5 1310129 3061 42569 6076 1277270 34145"
        " 0 46340 39858 0 0 0 0 105 651\n"
        "   8       0 sda 5000 10 400000 2000 1000 5 80000 3000 0 4000 5000\n"
        "garbage line\n");
    CHECK(s.ok);
    CHECK(s.disks.size() == 2);
    CHECK(s.disks[0].name == "nvme0n1");
    CHECK(s.disks[0].major == 259);
    CHECK(s.disks[0].reads == 12735ULL);
    CHECK(s.disks[0].sectors_read == 1310129ULL);
    CHECK(s.disks[0].writes == 42569ULL);
    CHECK(s.disks[0].sectors_written == 1277270ULL);
    CHECK(s.disks[0].ms_io == 46340ULL);
    CHECK(s.disks[1].name == "sda");
    CHECK(s.disks[1].ms_io == 4000ULL);

    CHECK(!tmog::parse_diskstats("").ok);
}

void test_rates() {
    tmog::DiskStat prev, cur;
    prev.sectors_read = 1000;
    prev.sectors_written = 2000;
    prev.ms_io = 100;
    cur.sectors_read = 2000; // +1000 sectors = 512000 bytes
    cur.sectors_written = 2000;
    cur.ms_io = 600; // +500ms busy
    tmog::DiskRates r = tmog::disk_rates(prev, cur, 2.0);
    CHECK(near_eq(r.read_bps, 512000.0 / 2.0));
    CHECK(near_eq(r.write_bps, 0.0));
    CHECK(near_eq(r.util_pct, 500.0 / 2000.0 * 100.0)); // 25%

    // wrap/reset guards
    tmog::DiskRates wrap = tmog::disk_rates(cur, prev, 2.0);
    CHECK(near_eq(wrap.read_bps, 0.0));
    CHECK(near_eq(tmog::disk_rates(prev, cur, 0.0).read_bps, 0.0));

    // util clamps at 100
    cur.ms_io = prev.ms_io + 5000;
    CHECK(near_eq(tmog::disk_rates(prev, cur, 1.0).util_pct, 100.0));
}

void test_block_devices() {
    FixtureFS fs;
    fs.add("sda/size", "1000000\n");
    fs.add("sda/queue/rotational", "1\n");
    fs.add("sda/queue/scheduler", "none [mq-deadline] kyber\n");
    fs.add("sda/device/model", "Samsung SSD 860  \n"); // sysfs pads with spaces
    fs.add("sda1/size", "999000\n");
    fs.add("sda1/partition", "1\n");
    fs.add("nvme0n1/size", "2000000\n");
    fs.add("nvme0n1/queue/rotational", "0\n");

    std::vector<tmog::BlockDevice> devs = tmog::read_block_devices(fs.root());
    CHECK(devs.size() == 3); // sorted: nvme0n1, sda, sda1
    CHECK(devs[0].name == "nvme0n1");
    CHECK(devs[0].rotational == 0);
    CHECK(!devs[0].is_partition);
    CHECK(devs[1].name == "sda");
    CHECK(devs[1].rotational == 1);
    CHECK(devs[1].size_bytes == 1000000ULL * 512ULL);
    CHECK(devs[1].model == "Samsung SSD 860"); // trimmed
    CHECK(devs[1].scheduler == "mq-deadline"); // brackets stripped
    CHECK(devs[2].name == "sda1");
    CHECK(devs[2].is_partition);
    CHECK(devs[2].rotational == -1); // partitions have no queue/
}

} // namespace

void run_tests_diskstats() {
    test_parse();
    test_rates();
    test_block_devices();
}
