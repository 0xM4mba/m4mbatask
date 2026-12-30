#include "harness.h"

#include "core/sysinfo.h"

namespace {

void test_os_release() {
    CHECK(tmog::parse_os_release_pretty_name(
              "PRETTY_NAME=\"Debian GNU/Linux 12 (bookworm)\"\n"
              "NAME=\"Debian GNU/Linux\"\n"
              "VERSION_ID=\"12\"\n") == "Debian GNU/Linux 12 (bookworm)");
    // fallback to NAME when PRETTY_NAME is missing
    CHECK(tmog::parse_os_release_pretty_name("NAME=Slackware\n") ==
          "Slackware");
    // PRETTY_NAME wins even when NAME comes first
    CHECK(tmog::parse_os_release_pretty_name(
              "NAME=x\nPRETTY_NAME='Single Quoted'\n") == "Single Quoted");
    CHECK(tmog::parse_os_release_pretty_name("").empty());
}

void test_btime() {
    CHECK(tmog::parse_btime("cpu  1 2 3 4\nbtime 1756000000\nctxt 5\n") ==
          1756000000ULL);
    CHECK(tmog::parse_btime("cpu  1 2 3 4\n") == 0ULL);
}

} // namespace

void run_tests_sysinfo() {
    test_os_release();
    test_btime();
}
