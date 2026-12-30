#ifndef EVILDOJO_TMOG_CORE_ACTIONS_H
#define EVILDOJO_TMOG_CORE_ACTIONS_H

#include <string>

namespace tmog {

// Outcome of one action attempt. message carries strerror(errno) on
// failure so frontends can show it verbatim.
struct ActionResult {
    bool ok;
    int error_no;
    std::string message;

    ActionResult() : ok(false), error_no(0) {}
};

// All functions reject pid <= 0 up front (EINVAL): kill(0)/kill(-1)
// address process groups and every process -- never through this API.
ActionResult send_signal(int pid, int sig);
ActionResult terminate_process(int pid); // SIGTERM, polite
ActionResult kill_process(int pid);      // SIGKILL, no appeal
ActionResult suspend_process(int pid);   // SIGSTOP
ActionResult resume_process(int pid);    // SIGCONT

// True while the pid exists and is not a zombie/dead entry.
bool process_running(int pid);

// SIGTERM, wait up to timeout_ms (polling), then SIGKILL if still alive.
// BLOCKS the calling thread for up to timeout_ms; run it off the UI
// thread or keep the timeout short.
ActionResult end_task(int pid, int timeout_ms);

// Unprivileged callers can only raise nice (lower the priority); going
// back down needs CAP_SYS_NICE or an RLIMIT_NICE allowance.
ActionResult set_nice(int pid, int nice_value);
ActionResult get_nice(int pid, int& out);

} // namespace tmog

#endif
