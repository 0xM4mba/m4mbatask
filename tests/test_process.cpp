#include "harness.h"
#include "fixture_fs.h"

#include "core/process.h"

#include <string>

namespace {

void test_pid_stat_comm_with_spaces() {
    // The classic landmine: comm containing spaces (and later, parens).
    tmog::ProcStat p = tmog::parse_pid_stat(
        "1234 (tmux: server) S 1 1234 1234 0 -1 4194560 8000 100 5 2 "
        "700 300 40 10 20 0 4 0 12345 178257920 2500 "
        "18446744073709551615 1 1 0 0 0 0 0 0 0 0 0 0 17 3 0 0 0 0 0");
    CHECK(p.ok);
    CHECK(p.pid == 1234);
    CHECK(p.comm == "tmux: server");
    CHECK(p.state == 'S');
    CHECK(p.ppid == 1);
    CHECK(p.minflt == 8000ULL);
    CHECK(p.majflt == 5ULL);
    CHECK(p.utime == 700ULL);
    CHECK(p.stime == 300ULL);
    CHECK(p.priority == 20);
    CHECK(p.nice == 0);
    CHECK(p.num_threads == 4);
    CHECK(p.starttime == 12345ULL);
    CHECK(p.vsize_bytes == 178257920ULL);
    CHECK(p.rss_pages == 2500);
}

void test_pid_stat_comm_with_parens() {
    // comm "((sd-pam))" must anchor on the LAST ')'.
    tmog::ProcStat p = tmog::parse_pid_stat(
        "42 (((sd-pam))) S 1 42 42 0 -1 4194624 100 0 0 0 "
        "1 2 0 0 20 -5 1 0 999 1000000 300");
    CHECK(p.ok);
    CHECK(p.comm == "((sd-pam))");
    CHECK(p.nice == -5);
}

void test_pid_stat_rejects_garbage() {
    CHECK(!tmog::parse_pid_stat("").ok);
    CHECK(!tmog::parse_pid_stat("1234 no parens here").ok);
    CHECK(!tmog::parse_pid_stat("1234 (truncated) S 1").ok);
}

void test_pid_statm_status_cmdline() {
    tmog::ProcStatm m = tmog::parse_pid_statm("44564 2500 1200 500 0 9000 0\n");
    CHECK(m.ok);
    CHECK(m.size_pages == 44564ULL);
    CHECK(m.resident_pages == 2500ULL);
    CHECK(m.shared_pages == 1200ULL);
    CHECK(!tmog::parse_pid_statm("x\n").ok);

    tmog::ProcStatus s = tmog::parse_pid_status(
        "Name:\tfoo\n"
        "Umask:\t0022\n"
        "Uid:\t1000\t1000\t1000\t1000\n"
        "Gid:\t1000\t1000\t1000\t1000\n"
        "VmSwap:\t     128 kB\n");
    CHECK(s.ok);
    CHECK(s.uid == 1000u);
    CHECK(s.vmswap_kib == 128ULL);
    CHECK(!tmog::parse_pid_status("Name:\tfoo\n").ok); // no Uid line

    std::string raw("/usr/bin/foo\0--bar\0baz\0", 23);
    CHECK(tmog::parse_cmdline(raw) == "/usr/bin/foo --bar baz");
    CHECK(tmog::parse_cmdline(std::string()) == ""); // kernel thread
}

void test_read_process_from_fixture_root() {
    FixtureFS fs;
    fs.add("4242/stat",
           "4242 (fake-proc) R 1 4242 4242 0 -1 4194304 10 0 2 0 "
           "500 250 0 0 20 0 3 0 1000 52428800 1024");
    fs.add("4242/statm", "12800 1024 256 100 0 500 0\n");
    fs.add("4242/status", "Name:\tfake-proc\nUid:\t0\t0\t0\t0\nVmSwap:\t64 kB\n");
    fs.add("4242/cmdline", std::string("/bin/fake\0-x", 12));
    fs.add("999/stat",
           "999 (kthread-like) S 0 0 0 0 -1 2129984 0 0 0 0 "
           "0 0 0 0 20 0 1 0 25 0 0");
    fs.add("999/cmdline", ""); // kernel threads have empty cmdline
    fs.add("not-a-pid/stat", "junk");

    std::vector<int> pids = tmog::list_pids(fs.root());
    CHECK(pids.size() == 2);
    CHECK(pids[0] == 999 && pids[1] == 4242); // numeric, not lexicographic

    tmog::ProcessInfo info;
    CHECK(tmog::read_process(4242, info, fs.root(), 4096));
    CHECK(info.stat.comm == "fake-proc");
    CHECK(info.cmdline == "/bin/fake -x");
    CHECK(info.user == "root"); // uid 0
    CHECK(info.status.vmswap_kib == 64ULL);
    CHECK(info.statm.shared_pages == 256ULL);
    CHECK(info.rss_bytes == 1024ULL * 4096ULL);

    tmog::ProcessInfo kt;
    CHECK(tmog::read_process(999, kt, fs.root(), 4096));
    CHECK(kt.cmdline == "[kthread-like]"); // bracket fallback
    CHECK(kt.stat.ppid == 0);

    tmog::ProcessInfo gone;
    CHECK(!tmog::read_process(31337, gone, fs.root(), 4096)); // vanished

    std::vector<tmog::ProcessInfo> all = tmog::read_all_processes(fs.root());
    CHECK(all.size() == 2);
}

void test_process_cpu_percent() {
    tmog::ProcStat prev, cur;
    prev.utime = 100;
    prev.stime = 50;
    cur.utime = 130;
    cur.stime = 70; // +50 jiffies of work
    // machine advanced 1000 jiffies -> 5% of total capacity
    CHECK(near_eq(tmog::process_cpu_percent(prev, cur, 1000), 5.0));
    CHECK(near_eq(tmog::process_cpu_percent(prev, cur, 0), 0.0));
    CHECK(near_eq(tmog::process_cpu_percent(cur, prev, 1000), 0.0)); // reuse
}

void test_build_tree() {
    std::vector<tmog::ProcessInfo> procs(5);
    int pids[] = {1, 2, 3, 4, 77};
    int ppids[] = {0, 1, 1, 2, 999}; // 77's parent is not in the snapshot
    for (int i = 0; i < 5; ++i) {
        procs[i].stat.pid = pids[i];
        procs[i].stat.ppid = ppids[i];
    }
    tmog::ProcessTree tree = tmog::build_process_tree(procs);
    CHECK(tree.roots.size() == 2);
    CHECK(tree.roots[0] == 1 && tree.roots[1] == 77); // orphan surfaces
    CHECK(tree.children[1].size() == 2);
    CHECK(tree.children[1][0] == 2 && tree.children[1][1] == 3);
    CHECK(tree.children[2].size() == 1 && tree.children[2][0] == 4);
    CHECK(tree.children.find(4) == tree.children.end());
}

} // namespace

void run_tests_process() {
    test_pid_stat_comm_with_spaces();
    test_pid_stat_comm_with_parens();
    test_pid_stat_rejects_garbage();
    test_pid_statm_status_cmdline();
    test_read_process_from_fixture_root();
    test_process_cpu_percent();
    test_build_tree();
}
