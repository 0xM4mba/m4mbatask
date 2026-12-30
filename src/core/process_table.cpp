#include "core/process_table.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>

namespace tmog {

namespace {

std::string lower(const std::string& s) {
    std::string out(s);
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(out[i])));
    return out;
}

struct RowLess {
    SortKey key;
    bool descending;

    bool operator()(const ProcessRow& a, const ProcessRow& b) const {
        int c = cmp(a, b);
        if (c == 0)
            return a.pid < b.pid; // stable tiebreak, direction-independent
        return descending ? c > 0 : c < 0;
    }

    static int cmp3(double a, double b) { return a < b ? -1 : (a > b ? 1 : 0); }

    int cmp(const ProcessRow& a, const ProcessRow& b) const {
        switch (key) {
        case SORT_PID:
            return a.pid - b.pid;
        case SORT_NAME:
            return lower(a.name).compare(lower(b.name));
        case SORT_USER:
            return lower(a.user).compare(lower(b.user));
        case SORT_CPU:
            return cmp3(a.cpu_pct, b.cpu_pct);
        case SORT_MEM:
            return cmp3(static_cast<double>(a.rss_bytes),
                        static_cast<double>(b.rss_bytes));
        case SORT_THREADS:
            return cmp3(static_cast<double>(a.threads),
                        static_cast<double>(b.threads));
        case SORT_STATE:
            return a.state - b.state;
        }
        return 0;
    }
};

// RowLess over indices into a fixed row vector (for sorting sibling lists
// without copying rows).
struct IndexLess {
    const std::vector<ProcessRow>* rows;
    RowLess less;

    bool operator()(size_t a, size_t b) const {
        return less((*rows)[a], (*rows)[b]);
    }
};

} // namespace

std::vector<ProcessRow> make_rows(const std::vector<ProcessInfo>& prev,
                                  const std::vector<ProcessInfo>& cur,
                                  unsigned long long total_jiffies_delta) {
    std::map<int, const ProcessInfo*> prev_by_pid;
    for (size_t i = 0; i < prev.size(); ++i)
        prev_by_pid[prev[i].stat.pid] = &prev[i];

    std::vector<ProcessRow> rows;
    rows.reserve(cur.size());
    for (size_t i = 0; i < cur.size(); ++i) {
        const ProcessInfo& p = cur[i];
        ProcessRow r;
        r.pid = p.stat.pid;
        r.ppid = p.stat.ppid;
        r.name = p.stat.comm;
        r.user = p.user;
        r.cmdline = p.cmdline;
        r.state = p.stat.state;
        r.rss_bytes = p.rss_bytes;
        r.vmswap_kib = p.status.vmswap_kib;
        r.nice = p.stat.nice;
        r.threads = p.stat.num_threads;
        std::map<int, const ProcessInfo*>::const_iterator it =
            prev_by_pid.find(r.pid);
        if (it != prev_by_pid.end())
            r.cpu_pct = process_cpu_percent(it->second->stat, p.stat,
                                            total_jiffies_delta);
        rows.push_back(r);
    }
    return rows;
}

void sort_rows(std::vector<ProcessRow>& rows, SortKey key, bool descending) {
    RowLess less;
    less.key = key;
    less.descending = descending;
    std::sort(rows.begin(), rows.end(), less);
}

std::vector<ProcessRow> tree_rows(const std::vector<ProcessRow>& rows,
                                  SortKey key, bool descending) {
    std::map<int, size_t> by_pid;
    for (size_t i = 0; i < rows.size(); ++i)
        by_pid[rows[i].pid] = i;

    // Roots vs children keyed by ppid. A self-parented pid would neither
    // be a root nor reachable, so treat it as a root explicitly.
    std::vector<size_t> roots;
    std::map<int, std::vector<size_t> > kids;
    for (size_t i = 0; i < rows.size(); ++i) {
        const ProcessRow& r = rows[i];
        if (r.ppid == r.pid || by_pid.find(r.ppid) == by_pid.end())
            roots.push_back(i);
        else
            kids[r.ppid].push_back(i);
    }

    RowLess less;
    less.key = key;
    less.descending = descending;
    IndexLess iless = {&rows, less};
    std::sort(roots.begin(), roots.end(), iless);
    for (std::map<int, std::vector<size_t> >::iterator it = kids.begin();
         it != kids.end(); ++it)
        std::sort(it->second.begin(), it->second.end(), iless);

    std::vector<ProcessRow> out;
    out.reserve(rows.size());
    std::vector<bool> visited(rows.size(), false);
    // explicit stack, children pushed in reverse so the sort winner pops
    // first; visited guards against malformed ppid data revisiting a row
    std::vector<std::pair<size_t, int> > stack;
    for (size_t i = roots.size(); i-- > 0;)
        stack.push_back(std::make_pair(roots[i], 0));
    while (!stack.empty()) {
        size_t idx = stack.back().first;
        int depth = stack.back().second;
        stack.pop_back();
        if (visited[idx])
            continue;
        visited[idx] = true;
        out.push_back(rows[idx]);
        out.back().depth = depth;
        std::map<int, std::vector<size_t> >::const_iterator c =
            kids.find(rows[idx].pid);
        if (c != kids.end())
            for (size_t i = c->second.size(); i-- > 0;)
                stack.push_back(std::make_pair(c->second[i], depth + 1));
    }

    // ppid cycles are unreachable from any root; surface them flat so the
    // output never loses rows
    std::vector<size_t> leftovers;
    for (size_t i = 0; i < rows.size(); ++i)
        if (!visited[i])
            leftovers.push_back(i);
    std::sort(leftovers.begin(), leftovers.end(), iless);
    for (size_t i = 0; i < leftovers.size(); ++i) {
        out.push_back(rows[leftovers[i]]);
        out.back().depth = 0;
    }
    return out;
}

std::vector<ProcessRow> filter_rows(const std::vector<ProcessRow>& rows,
                                    const std::string& query) {
    if (query.empty())
        return rows;
    std::string needle = lower(query);
    std::vector<ProcessRow> out;
    for (size_t i = 0; i < rows.size(); ++i) {
        const ProcessRow& r = rows[i];
        char pidstr[16];
        std::snprintf(pidstr, sizeof pidstr, "%d", r.pid);
        if (lower(r.name).find(needle) != std::string::npos ||
            lower(r.cmdline).find(needle) != std::string::npos ||
            lower(r.user).find(needle) != std::string::npos ||
            std::string(pidstr).find(needle) != std::string::npos)
            out.push_back(r);
    }
    return out;
}

} // namespace tmog
