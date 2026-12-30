#ifndef EVILDOJO_TMOG_CORE_PROCESS_TABLE_H
#define EVILDOJO_TMOG_CORE_PROCESS_TABLE_H

#include "core/process.h"

#include <string>
#include <vector>

namespace tmog {

// The row shape every frontend consumes: a joined view of two process
// snapshots (cpu_pct needs a delta) plus display fields.
struct ProcessRow {
    int pid, ppid;
    std::string name, user, cmdline;
    char state;
    double cpu_pct;
    unsigned long long rss_bytes, vmswap_kib;
    long nice, threads;
    int depth; // filled by tree_rows(); stays 0 in flat views

    ProcessRow()
        : pid(0), ppid(0), state('?'), cpu_pct(0), rss_bytes(0),
          vmswap_kib(0), nice(0), threads(0), depth(0) {}
};

enum SortKey {
    SORT_PID,
    SORT_NAME,
    SORT_USER,
    SORT_CPU,
    SORT_MEM,
    SORT_THREADS,
    SORT_STATE
};

// Rows for `cur`; cpu_pct is 0 for pids without a prev sample.
std::vector<ProcessRow> make_rows(const std::vector<ProcessInfo>& prev,
                                  const std::vector<ProcessInfo>& cur,
                                  unsigned long long total_jiffies_delta);

// Deterministic: equal keys always fall back to pid ascending, whatever the
// direction, so refreshes never shuffle equal rows.
void sort_rows(std::vector<ProcessRow>& rows, SortKey key, bool descending);

// Case-insensitive substring match over name, cmdline, user, and the pid in
// decimal. Empty query returns everything.
std::vector<ProcessRow> filter_rows(const std::vector<ProcessRow>& rows,
                                    const std::string& query);

// Depth-first flatten of the ppid hierarchy with depth filled in: every
// parent immediately precedes its subtree, siblings ordered by (key,
// descending) with the usual pid tiebreak. Rows whose ppid is absent
// (init, kernel threads, or parents dropped by a filter) surface as
// roots, so filter_rows -> tree_rows composes. Output always has the
// same size as the input; rows trapped in bogus ppid cycles are appended
// flat rather than dropped.
std::vector<ProcessRow> tree_rows(const std::vector<ProcessRow>& rows,
                                  SortKey key, bool descending);

} // namespace tmog

#endif
