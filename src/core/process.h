#ifndef EVILDOJO_TMOG_CORE_PROCESS_H
#define EVILDOJO_TMOG_CORE_PROCESS_H

#include <map>
#include <string>
#include <vector>

#include <sys/types.h>

namespace tmog {

// /proc/[pid]/stat. comm may contain spaces and parentheses; the parser
// anchors on the first '(' and the LAST ')'.
struct ProcStat {
    bool ok;
    int pid;
    std::string comm; // without the parentheses
    char state;
    int ppid;
    unsigned long long minflt, majflt;
    unsigned long long utime, stime; // jiffies
    long priority, nice;
    long num_threads;
    unsigned long long starttime; // jiffies since boot
    unsigned long long vsize_bytes;
    long rss_pages;

    ProcStat()
        : ok(false), pid(0), state('?'), ppid(0), minflt(0), majflt(0),
          utime(0), stime(0), priority(0), nice(0), num_threads(0),
          starttime(0), vsize_bytes(0), rss_pages(0) {}
};

ProcStat parse_pid_stat(const std::string& text);

// /proc/[pid]/statm, first three fields, in pages.
struct ProcStatm {
    bool ok;
    unsigned long long size_pages, resident_pages, shared_pages;

    ProcStatm() : ok(false), size_pages(0), resident_pages(0), shared_pages(0) {}
};

ProcStatm parse_pid_statm(const std::string& text);

// The /proc/[pid]/status fields we need beyond stat.
struct ProcStatus {
    bool ok;
    uid_t uid; // real uid (first value of the Uid: line)
    unsigned long long vmswap_kib;

    ProcStatus() : ok(false), uid(0), vmswap_kib(0) {}
};

ProcStatus parse_pid_status(const std::string& text);

// NUL-separated argv -> single-space-joined command line ("" for kernel
// threads, whose cmdline file is empty).
std::string parse_cmdline(const std::string& raw);

struct ProcessInfo {
    ProcStat stat;
    ProcStatm statm;
    ProcStatus status;
    std::string cmdline; // "[comm]" when the process has no argv
    std::string user;    // username, or the uid in decimal when unknown
    unsigned long long rss_bytes;

    ProcessInfo() : rss_bytes(0) {}
};

// All-numeric entries of proc_root, sorted ascending.
std::vector<int> list_pids(const std::string& proc_root = "/proc");

// False when the pid vanished (stat unreadable). page_size 0 = sysconf.
bool read_process(int pid, ProcessInfo& out,
                  const std::string& proc_root = "/proc",
                  long page_size = 0);

std::vector<ProcessInfo> read_all_processes(const std::string& proc_root = "/proc");

// getpwuid with a process-lifetime cache; falls back to the uid in decimal.
std::string username_for_uid(uid_t uid);

// Percent of total machine capacity (Windows-Task-Manager convention: a
// fully busy thread on an N-cpu box reads ~100/N). total_jiffies_delta is
// the aggregate cpu-line delta over the same interval.
double process_cpu_percent(const ProcStat& prev, const ProcStat& cur,
                           unsigned long long total_jiffies_delta);

// Children keyed by parent pid; roots = ppid 0 or ppid not in the snapshot
// (orphans surface at top level rather than disappearing).
struct ProcessTree {
    std::vector<int> roots;                    // sorted
    std::map<int, std::vector<int> > children; // sorted child lists
};

ProcessTree build_process_tree(const std::vector<ProcessInfo>& procs);

} // namespace tmog

#endif
