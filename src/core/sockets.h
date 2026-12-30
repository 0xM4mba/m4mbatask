#ifndef EVILDOJO_TMOG_CORE_SOCKETS_H
#define EVILDOJO_TMOG_CORE_SOCKETS_H

#include <map>
#include <string>
#include <vector>

#include <sys/types.h>

namespace tmog {

// One row of /proc/net/{tcp,tcp6,udp,udp6}.
struct SocketEntry {
    std::string proto;       // "tcp", "udp", "tcp6", "udp6"
    std::string local_addr, remote_addr;
    int local_port, remote_port;
    int state; // TCP state code; meaningless for udp
    uid_t uid;
    unsigned long long inode;

    SocketEntry() : local_port(0), remote_port(0), state(0), uid(0), inode(0) {}
};

// The kernel prints each 32-bit word of the address as host-endian hex, so
// on x86 the bytes read back-to-front: "0100007F" is 127.0.0.1.
std::string decode_hex_ip4(const std::string& hex8);
std::string decode_hex_ip6(const std::string& hex32); // compressed form

const char* tcp_state_name(int state); // "ESTABLISHED", "LISTEN", ...

std::vector<SocketEntry> parse_socket_table(const std::string& text,
                                            const std::string& proto,
                                            bool ipv6);

// /proc/net/unix rows we care about.
struct UnixSocket {
    unsigned long long inode;
    int type;         // SOCK_STREAM=1, SOCK_DGRAM=2, ...
    std::string path; // empty for unnamed/abstract without a name

    UnixSocket() : inode(0), type(0) {}
};

std::vector<UnixSocket> parse_unix_table(const std::string& text);

// Live tables from /proc/net/*.
std::vector<SocketEntry> read_socket_tables();
std::vector<UnixSocket> read_unix_table();

// socket inode -> owning pid, built by walking /proc/[pid]/fd symlinks.
// Unreadable fd dirs (other users' processes) are skipped silently, so an
// unprivileged run maps only its own user's sockets -- same as the original.
std::map<unsigned long long, int> map_socket_inodes(
    const std::string& proc_root = "/proc");

} // namespace tmog

#endif
