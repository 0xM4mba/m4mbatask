#include "harness.h"

#include "core/actions.h"
#include "core/fileio.h"
#include "core/process.h"

#include <cerrno>
#include <cstdio>
#include <ctime>
#include <string>

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

// Fork a child that idles forever. A pipe handshake guarantees it has
// finished setting up (e.g. ignoring SIGTERM) before the parent acts.
int spawn_child(bool ignore_sigterm) {
    int fds[2];
    if (pipe(fds) != 0)
        return -1;
    pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        if (ignore_sigterm)
            signal(SIGTERM, SIG_IGN);
        close(fds[0]);
        if (write(fds[1], "r", 1) != 1)
            _exit(1);
        close(fds[1]);
        for (;;)
            pause();
        _exit(0); // unreachable
    }
    close(fds[1]);
    char c;
    ssize_t got = read(fds[0], &c, 1); // block until the child is ready
    close(fds[0]);
    return got == 1 ? pid : -1;
}

char state_of(int pid) {
    char path[48];
    std::snprintf(path, sizeof path, "/proc/%d/stat", pid);
    std::string text;
    if (!tmog::read_file(path, text))
        return '?';
    tmog::ProcStat st = tmog::parse_pid_stat(text);
    return st.ok ? st.state : '?';
}

// Poll until the child reaches `want` (10ms steps, bounded); returns the
// last observed state so failures print something useful.
char wait_for_state(int pid, char want, int timeout_ms) {
    char seen = '?';
    for (int waited = 0; waited < timeout_ms; waited += 10) {
        seen = state_of(pid);
        if (seen == want)
            return seen;
        struct timespec ts = {0, 10 * 1000000L};
        nanosleep(&ts, 0);
    }
    return seen;
}

// A pid that currently maps to nothing (for ESRCH paths).
int find_dead_pid() {
    for (int candidate = 3999999; candidate > 3999900; --candidate)
        if (kill(candidate, 0) == -1 && errno == ESRCH)
            return candidate;
    return -1; // absurdly busy box; caller skips
}

void test_terminate_and_reap() {
    int pid = spawn_child(false);
    CHECK(pid > 0);
    CHECK(tmog::process_running(pid));

    tmog::ActionResult r = tmog::terminate_process(pid);
    CHECK(r.ok);

    int status = 0;
    CHECK(waitpid(pid, &status, 0) == pid);
    CHECK(WIFSIGNALED(status));
    CHECK(WTERMSIG(status) == SIGTERM);
    CHECK(!tmog::process_running(pid)); // reaped: gone entirely
}

void test_kill_force() {
    int pid = spawn_child(false);
    CHECK(pid > 0);
    CHECK(tmog::kill_process(pid).ok);
    int status = 0;
    CHECK(waitpid(pid, &status, 0) == pid);
    CHECK(WIFSIGNALED(status));
    CHECK(WTERMSIG(status) == SIGKILL);
}

void test_suspend_resume() {
    int pid = spawn_child(false);
    CHECK(pid > 0);

    CHECK(tmog::suspend_process(pid).ok);
    CHECK(wait_for_state(pid, 'T', 2000) == 'T'); // stopped

    CHECK(tmog::resume_process(pid).ok);
    CHECK(wait_for_state(pid, 'S', 2000) == 'S'); // sleeping again

    CHECK(tmog::kill_process(pid).ok);
    CHECK(waitpid(pid, 0, 0) == pid);
}

void test_end_task_escalates_to_sigkill() {
    // This child ignores SIGTERM; end_task must fall through to SIGKILL.
    int pid = spawn_child(true);
    CHECK(pid > 0);
    tmog::ActionResult r = tmog::end_task(pid, 200);
    CHECK(r.ok);
    int status = 0;
    CHECK(waitpid(pid, &status, 0) == pid);
    CHECK(WIFSIGNALED(status));
    CHECK(WTERMSIG(status) == SIGKILL);
}

void test_end_task_polite_when_term_works() {
    int pid = spawn_child(false);
    CHECK(pid > 0);
    tmog::ActionResult r = tmog::end_task(pid, 2000);
    CHECK(r.ok);
    int status = 0;
    CHECK(waitpid(pid, &status, 0) == pid);
    CHECK(WIFSIGNALED(status));
    CHECK(WTERMSIG(status) == SIGTERM); // never reached SIGKILL
}

void test_renice() {
    int pid = spawn_child(false);
    CHECK(pid > 0);

    int base = 0;
    CHECK(tmog::get_nice(pid, base).ok);

    int target = base < 15 ? base + 5 : 19;
    if (target != base) {
        CHECK(tmog::set_nice(pid, target).ok); // raising nice always allowed
        int now = -99;
        CHECK(tmog::get_nice(pid, now).ok);
        CHECK(now == target);

        tmog::ActionResult lower = tmog::set_nice(pid, base);
        if (geteuid() == 0)
            CHECK(lower.ok); // root may lower freely
        else
            CHECK(!lower.ok && (lower.error_no == EACCES ||
                                lower.error_no == EPERM));
    }

    CHECK(tmog::kill_process(pid).ok);
    CHECK(waitpid(pid, 0, 0) == pid);
}

void test_guards_and_errors() {
    // pid group / broadcast values must be rejected before reaching kill()
    CHECK(!tmog::send_signal(0, SIGTERM).ok);
    CHECK(tmog::send_signal(0, SIGTERM).error_no == EINVAL);
    CHECK(!tmog::send_signal(-1, SIGKILL).ok);
    CHECK(!tmog::terminate_process(-5).ok);
    int n;
    CHECK(!tmog::get_nice(0, n).ok);
    CHECK(!tmog::process_running(0));
    CHECK(!tmog::process_running(-1));

    int dead = find_dead_pid();
    if (dead > 0) {
        tmog::ActionResult r = tmog::terminate_process(dead);
        CHECK(!r.ok);
        CHECK(r.error_no == ESRCH);
        CHECK(!r.message.empty());
        CHECK(!tmog::process_running(dead));
    }
}

} // namespace

void run_tests_actions() {
    test_terminate_and_reap();
    test_kill_force();
    test_suspend_resume();
    test_end_task_escalates_to_sigkill();
    test_end_task_polite_when_term_works();
    test_renice();
    test_guards_and_errors();
}
