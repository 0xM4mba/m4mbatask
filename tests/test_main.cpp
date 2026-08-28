// Test runner: each suite lives in its own file and registers nothing --
// it is just a function called from here. Plain asserts, zero framework.

#include "harness.h"

int g_checks = 0;
int g_fails = 0;

void run_tests_proc_stat();
void run_tests_meminfo();
void run_tests_loadavg();
void run_tests_cpuinfo();
void run_tests_vmstat_pressure();
void run_tests_process();
void run_tests_process_table();
void run_tests_diskstats();
void run_tests_netdev();
void run_tests_hwmon();
void run_tests_battery_rapl();
void run_tests_sockets();
void run_tests_sysinfo();
void run_tests_history();
void run_tests_actions();
void run_tests_arcstats();
void run_tests_settings();
void run_tests_gpu();

int main() {
    run_tests_proc_stat();
    run_tests_meminfo();
    run_tests_loadavg();
    run_tests_cpuinfo();
    run_tests_vmstat_pressure();
    run_tests_process();
    run_tests_process_table();
    run_tests_diskstats();
    run_tests_netdev();
    run_tests_hwmon();
    run_tests_battery_rapl();
    run_tests_sockets();
    run_tests_sysinfo();
    run_tests_history();
    run_tests_actions();
    run_tests_arcstats();
    run_tests_settings();
    run_tests_gpu();

    if (g_fails == 0) {
        std::printf("OK: %d checks passed\n", g_checks);
        return 0;
    }
    std::printf("FAILED: %d of %d checks\n", g_fails, g_checks);
    return 1;
}
