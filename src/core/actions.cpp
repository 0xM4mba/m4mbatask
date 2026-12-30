#include "core/actions.h"

#include "core/fileio.h"
#include "core/process.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <ctime>

#include <signal.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <sys/types.h>

namespace tmog {

namespace {

ActionResult success() {
    ActionResult r;
    r.ok = true;
    return r;
}

ActionResult failure(int err) {
    ActionResult r;
    r.error_no = err;
    r.message = std::strerror(err);
    return r;
}

void sleep_ms(long ms) {
    timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, 0);
}

} // namespace

ActionResult send_signal(int pid, int sig) {
    if (pid <= 0)
        return failure(EINVAL);
    if (kill(pid, sig) != 0)
        return failure(errno);
    return success();
}

ActionResult terminate_process(int pid) { return send_signal(pid, SIGTERM); }
ActionResult kill_process(int pid) { return send_signal(pid, SIGKILL); }
ActionResult suspend_process(int pid) { return send_signal(pid, SIGSTOP); }
ActionResult resume_process(int pid) { return send_signal(pid, SIGCONT); }

bool process_running(int pid) {
    if (pid <= 0)
        return false;
    char path[48];
    std::snprintf(path, sizeof path, "/proc/%d/stat", pid);
    std::string text;
    if (!read_file(path, text))
        return false;
    ProcStat st = parse_pid_stat(text);
    // a zombie still has a /proc entry until its parent reaps it
    return st.ok && st.state != 'Z' && st.state != 'X';
}

ActionResult end_task(int pid, int timeout_ms) {
    ActionResult r = send_signal(pid, SIGTERM);
    if (!r.ok)
        return r;
    const long step_ms = 20;
    for (long waited = 0; waited < timeout_ms; waited += step_ms) {
        if (!process_running(pid))
            return r; // went down politely
        sleep_ms(step_ms);
    }
    if (!process_running(pid))
        return r;
    return send_signal(pid, SIGKILL);
}

ActionResult set_nice(int pid, int nice_value) {
    if (pid <= 0)
        return failure(EINVAL);
    if (setpriority(PRIO_PROCESS, static_cast<id_t>(pid), nice_value) != 0)
        return failure(errno);
    return success();
}

ActionResult get_nice(int pid, int& out) {
    if (pid <= 0)
        return failure(EINVAL);
    errno = 0; // -1 is a legal nice value; errno disambiguates
    int v = getpriority(PRIO_PROCESS, static_cast<id_t>(pid));
    if (v == -1 && errno != 0)
        return failure(errno);
    out = v;
    return success();
}

} // namespace tmog
