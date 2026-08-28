#include "core/process.h"

#include "core/fileio.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <sstream>

#include <pwd.h>
#include <unistd.h>

namespace tmog {

ProcStat parse_pid_stat(const std::string& text) {
    ProcStat p;
    size_t lp = text.find('(');
    size_t rp = text.rfind(')');
    if (lp == std::string::npos || rp == std::string::npos || rp < lp)
        return ProcStat();
    if (std::sscanf(text.c_str(), "%d", &p.pid) != 1)
        return ProcStat();
    p.comm = text.substr(lp + 1, rp - lp - 1);

    int pgrp, session, tty, tpgid;
    unsigned flags;
    unsigned long long cminflt, cmajflt;
    long long cutime, cstime;
    long itreal;
    int n = std::sscanf(
        text.c_str() + rp + 1,
        " %c %d %d %d %d %d %u %llu %llu %llu %llu %llu %llu %lld %lld"
        " %ld %ld %ld %ld %llu %llu %ld",
        &p.state, &p.ppid, &pgrp, &session, &tty, &tpgid, &flags,
        &p.minflt, &cminflt, &p.majflt, &cmajflt, &p.utime, &p.stime,
        &cutime, &cstime, &p.priority, &p.nice, &p.num_threads, &itreal,
        &p.starttime, &p.vsize_bytes, &p.rss_pages);
    if (n != 22)
        return ProcStat();
    p.ok = true;
    return p;
}

ProcStatm parse_pid_statm(const std::string& text) {
    ProcStatm m;
    m.ok = std::sscanf(text.c_str(), "%llu %llu %llu", &m.size_pages,
                       &m.resident_pages, &m.shared_pages) == 3;
    return m.ok ? m : ProcStatm();
}

ProcStatus parse_pid_status(const std::string& text) {
    ProcStatus s;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (line.compare(0, 4, "Uid:") == 0) {
            unsigned long long uid;
            if (std::sscanf(line.c_str() + 4, " %llu", &uid) == 1) {
                s.uid = static_cast<uid_t>(uid);
                s.ok = true;
            }
        } else if (line.compare(0, 7, "VmSwap:") == 0) {
            std::sscanf(line.c_str() + 7, " %llu", &s.vmswap_kib);
        }
    }
    return s.ok ? s : ProcStatus();
}

std::string parse_cmdline(const std::string& raw) {
    std::string out;
    std::string token;
    for (size_t i = 0; i <= raw.size(); ++i) {
        if (i == raw.size() || raw[i] == '\0') {
            if (!token.empty()) {
                if (!out.empty())
                    out += ' ';
                out += token;
                token.clear();
            }
        } else {
            token += raw[i];
        }
    }
    return out;
}

std::vector<int> list_pids(const std::string& proc_root) {
    std::vector<int> pids;
    std::vector<std::string> names = list_dir(proc_root);
    for (size_t i = 0; i < names.size(); ++i) {
        const std::string& n = names[i];
        bool numeric = !n.empty();
        for (size_t j = 0; j < n.size() && numeric; ++j)
            numeric = std::isdigit(static_cast<unsigned char>(n[j])) != 0;
        if (numeric)
            pids.push_back(std::atoi(n.c_str()));
    }
    std::sort(pids.begin(), pids.end());
    return pids;
}

std::string username_for_uid(uid_t uid) {
    static std::map<uid_t, std::string> cache; // single-threaded core
    std::map<uid_t, std::string>::const_iterator it = cache.find(uid);
    if (it != cache.end())
        return it->second;

    std::string name;
    passwd pwd;
    passwd* result = 0;
    char buf[4096];
    if (getpwuid_r(uid, &pwd, buf, sizeof buf, &result) == 0 && result)
        name = pwd.pw_name;
    else {
        char num[16];
        std::snprintf(num, sizeof num, "%lu", static_cast<unsigned long>(uid));
        name = num;
    }
    cache[uid] = name;
    return name;
}

bool read_process(int pid, ProcessInfo& out, const std::string& proc_root,
                  long page_size) {
    char pidbuf[16];
    std::snprintf(pidbuf, sizeof pidbuf, "%d", pid);
    std::string base = proc_root + "/" + pidbuf;

    std::string text;
    if (!read_file(base + "/stat", text))
        return false;
    out = ProcessInfo();
    out.stat = parse_pid_stat(text);
    if (!out.stat.ok)
        return false;

    if (read_file(base + "/statm", text))
        out.statm = parse_pid_statm(text);
    if (read_file(base + "/status", text))
        out.status = parse_pid_status(text);
    if (read_file(base + "/cmdline", text))
        out.cmdline = parse_cmdline(text);
    if (out.cmdline.empty())
        out.cmdline = "[" + out.stat.comm + "]";

    out.user = out.status.ok ? username_for_uid(out.status.uid) : "?";
    if (page_size <= 0)
        page_size = sysconf(_SC_PAGESIZE);
    out.rss_bytes = out.stat.rss_pages > 0
        ? static_cast<unsigned long long>(out.stat.rss_pages) * page_size
        : 0;
    return true;
}

std::vector<ProcessInfo> read_all_processes(const std::string& proc_root) {
    std::vector<ProcessInfo> procs;
    std::vector<int> pids = list_pids(proc_root);
    procs.reserve(pids.size());
    for (size_t i = 0; i < pids.size(); ++i) {
        ProcessInfo info;
        if (read_process(pids[i], info, proc_root))
            procs.push_back(info); // vanished pids are simply skipped
    }
    return procs;
}

double process_cpu_percent(const ProcStat& prev, const ProcStat& cur,
                           unsigned long long total_jiffies_delta) {
    if (total_jiffies_delta == 0)
        return 0.0;
    unsigned long long p = prev.utime + prev.stime;
    unsigned long long c = cur.utime + cur.stime;
    if (c <= p) // pid reuse or no work
        return 0.0;
    return 100.0 * static_cast<double>(c - p)
                 / static_cast<double>(total_jiffies_delta);
}

ProcessTree build_process_tree(const std::vector<ProcessInfo>& procs) {
    ProcessTree tree;
    std::map<int, bool> present;
    for (size_t i = 0; i < procs.size(); ++i)
        present[procs[i].stat.pid] = true;
    for (size_t i = 0; i < procs.size(); ++i) {
        int pid = procs[i].stat.pid;
        int ppid = procs[i].stat.ppid;
        if (ppid == 0 || !present.count(ppid))
            tree.roots.push_back(pid);
        else
            tree.children[ppid].push_back(pid);
    }
    std::sort(tree.roots.begin(), tree.roots.end());
    for (std::map<int, std::vector<int> >::iterator it = tree.children.begin();
         it != tree.children.end(); ++it)
        std::sort(it->second.begin(), it->second.end());
    return tree;
}

} // namespace tmog
