#include "harness.h"

#include "core/process_table.h"

namespace {

tmog::ProcessInfo make_info(int pid, const char* comm, const char* user,
                            unsigned long long utime,
                            unsigned long long rss_bytes) {
    tmog::ProcessInfo p;
    p.stat.ok = true;
    p.stat.pid = pid;
    p.stat.comm = comm;
    p.stat.utime = utime;
    p.stat.state = 'S';
    p.user = user;
    p.cmdline = std::string("/bin/") + comm;
    p.rss_bytes = rss_bytes;
    return p;
}

void test_make_rows_delta() {
    std::vector<tmog::ProcessInfo> prev, cur;
    prev.push_back(make_info(10, "steady", "root", 100, 1000));
    prev.push_back(make_info(20, "burner", "dm", 100, 2000));
    cur.push_back(make_info(10, "steady", "root", 100, 1000)); // no work
    cur.push_back(make_info(20, "burner", "dm", 600, 2000));   // +500
    cur.push_back(make_info(30, "newborn", "dm", 50, 3000));   // no prev

    std::vector<tmog::ProcessRow> rows = tmog::make_rows(prev, cur, 1000);
    CHECK(rows.size() == 3);
    CHECK(near_eq(rows[0].cpu_pct, 0.0));  // steady
    CHECK(near_eq(rows[1].cpu_pct, 50.0)); // burner
    CHECK(near_eq(rows[2].cpu_pct, 0.0));  // newborn: no baseline yet
    CHECK(rows[1].name == "burner");
    CHECK(rows[2].rss_bytes == 3000ULL);
}

void test_sort_deterministic_ties() {
    std::vector<tmog::ProcessRow> rows(4);
    int pids[] = {40, 10, 30, 20};
    double cpu[] = {5.0, 1.0, 5.0, 1.0};
    for (int i = 0; i < 4; ++i) {
        rows[i].pid = pids[i];
        rows[i].cpu_pct = cpu[i];
        rows[i].name = "same";
    }
    tmog::sort_rows(rows, tmog::SORT_CPU, true); // descending
    // ties broken by pid ascending in BOTH directions
    CHECK(rows[0].pid == 30 && rows[1].pid == 40);
    CHECK(rows[2].pid == 10 && rows[3].pid == 20);
    tmog::sort_rows(rows, tmog::SORT_CPU, false); // ascending
    CHECK(rows[0].pid == 10 && rows[1].pid == 20);
    CHECK(rows[2].pid == 30 && rows[3].pid == 40);

    // name sort is case-insensitive
    std::vector<tmog::ProcessRow> named(2);
    named[0].pid = 1;
    named[0].name = "zsh";
    named[1].pid = 2;
    named[1].name = "Xorg";
    tmog::sort_rows(named, tmog::SORT_NAME, false);
    CHECK(named[0].name == "Xorg");
}

void test_filter() {
    std::vector<tmog::ProcessRow> rows(3);
    rows[0].pid = 100;
    rows[0].name = "Firefox";
    rows[0].user = "darkmage";
    rows[0].cmdline = "/usr/lib/firefox/firefox";
    rows[1].pid = 200;
    rows[1].name = "bash";
    rows[1].user = "root";
    rows[1].cmdline = "-bash";
    rows[2].pid = 1002;
    rows[2].name = "sshd";
    rows[2].user = "root";
    rows[2].cmdline = "sshd: darkmage [priv]";

    CHECK(tmog::filter_rows(rows, "").size() == 3);
    CHECK(tmog::filter_rows(rows, "FIREFOX").size() == 1); // case-insensitive
    CHECK(tmog::filter_rows(rows, "darkmage").size() == 2); // user + cmdline
    CHECK(tmog::filter_rows(rows, "100").size() == 2);      // pids 100, 1002
    CHECK(tmog::filter_rows(rows, "nomatch").empty());
}

} // namespace

void run_tests_process_table() {
    test_make_rows_delta();
    test_sort_deterministic_ties();
    test_filter();
}
