#include "harness.h"
#include "fixture_fs.h"

#include "core/sockets.h"

#include <cstring>

namespace {

void test_ip_decode() {
    // The kernel prints each 32-bit word host-endian, so bytes read
    // back-to-front on x86.
    CHECK(tmog::decode_hex_ip4("0100007F") == "127.0.0.1");
    CHECK(tmog::decode_hex_ip4("0101A8C0") == "192.168.1.1");
    CHECK(tmog::decode_hex_ip4("00000000") == "0.0.0.0");
    CHECK(tmog::decode_hex_ip4("short").empty());

    CHECK(tmog::decode_hex_ip6("00000000000000000000000001000000") == "::1");
    CHECK(tmog::decode_hex_ip6("00000000000000000000000000000000") == "::");
    CHECK(tmog::decode_hex_ip6("000080FE000000000000000001000000") ==
          "fe80::1");
    CHECK(tmog::decode_hex_ip6("bogus").empty());
}

void test_state_names() {
    CHECK(!std::strcmp(tmog::tcp_state_name(1), "ESTABLISHED"));
    CHECK(!std::strcmp(tmog::tcp_state_name(10), "LISTEN"));
    CHECK(!std::strcmp(tmog::tcp_state_name(6), "TIME_WAIT"));
    CHECK(!std::strcmp(tmog::tcp_state_name(0), "?"));
    CHECK(!std::strcmp(tmog::tcp_state_name(99), "?"));
}

void test_tcp_table() {
    std::vector<tmog::SocketEntry> e = tmog::parse_socket_table(
        "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when"
        " retrnsmt   uid  timeout inode\n"
        "   0: 0100007F:0016 00000000:0000 0A 00000000:00000000 00:00000000"
        " 00000000  1000        0 34567 1 0000000000000000 100 0 0 10 0\n"
        "   1: 0101A8C0:9C40 0201A8C0:01BB 01 00000000:00000000 00:00000000"
        " 00000000     0        0 34568 1 0000000000000000 20 4 30 10 -1\n",
        "tcp", false);
    CHECK(e.size() == 2);
    CHECK(e[0].proto == "tcp");
    CHECK(e[0].local_addr == "127.0.0.1");
    CHECK(e[0].local_port == 0x16); // 22
    CHECK(e[0].remote_addr == "0.0.0.0");
    CHECK(e[0].state == 10); // LISTEN
    CHECK(e[0].uid == 1000u);
    CHECK(e[0].inode == 34567ULL);
    CHECK(e[1].local_addr == "192.168.1.1");
    CHECK(e[1].local_port == 0x9C40); // 40000
    CHECK(e[1].remote_addr == "192.168.1.2");
    CHECK(e[1].remote_port == 0x01BB); // 443
    CHECK(e[1].state == 1); // ESTABLISHED

    CHECK(tmog::parse_socket_table("", "tcp", false).empty());
    CHECK(tmog::parse_socket_table("header only\n", "tcp", false).empty());
}

void test_tcp6_table() {
    std::vector<tmog::SocketEntry> e = tmog::parse_socket_table(
        "  sl  local_address                         remote_address"
        "                        st tx_queue rx_queue tr tm->when retrnsmt"
        "   uid  timeout inode\n"
        "   0: 00000000000000000000000001000000:1F90"
        " 00000000000000000000000000000000:0000 0A 00000000:00000000"
        " 00:00000000 00000000  1000        0 45678 1 0000000000000000"
        " 100 0 0 10 0\n",
        "tcp6", true);
    CHECK(e.size() == 1);
    CHECK(e[0].local_addr == "::1");
    CHECK(e[0].local_port == 0x1F90); // 8080
    CHECK(e[0].remote_addr == "::");
    CHECK(e[0].inode == 45678ULL);
}

void test_unix_table() {
    std::vector<tmog::UnixSocket> u = tmog::parse_unix_table(
        "Num       RefCount Protocol Flags    Type St Inode Path\n"
        "0000000012345678: 00000002 00000000 00010000 0001 01 23456"
        " /run/foo.sock\n"
        "0000000087654321: 00000002 00000000 00000000 0002 01 23457\n");
    CHECK(u.size() == 2);
    CHECK(u[0].inode == 23456ULL);
    CHECK(u[0].type == 1); // SOCK_STREAM
    CHECK(u[0].path == "/run/foo.sock");
    CHECK(u[1].inode == 23457ULL);
    CHECK(u[1].type == 2); // SOCK_DGRAM
    CHECK(u[1].path.empty()); // unnamed
}

void test_inode_map() {
    FixtureFS fs;
    fs.add("555/stat", "x"); // makes 555 a pid dir
    fs.add_symlink("555/fd/3", "socket:[34567]");
    fs.add_symlink("555/fd/4", "/dev/null");
    fs.add_symlink("555/fd/5", "socket:[99999]");
    fs.add("666/stat", "x"); // pid with no fd dir at all

    std::map<unsigned long long, int> m = tmog::map_socket_inodes(fs.root());
    CHECK(m.size() == 2);
    CHECK(m[34567ULL] == 555);
    CHECK(m[99999ULL] == 555);
    CHECK(m.find(1ULL) == m.end());
}

} // namespace

void run_tests_sockets() {
    test_ip_decode();
    test_state_names();
    test_tcp_table();
    test_tcp6_table();
    test_unix_table();
    test_inode_map();
}
