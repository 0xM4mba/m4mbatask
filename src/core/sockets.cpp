#include "core/sockets.h"

#include "core/fileio.h"
#include "core/process.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

#include <unistd.h>

namespace tmog {

std::string decode_hex_ip4(const std::string& hex8) {
    if (hex8.size() != 8)
        return std::string();
    unsigned long v = std::strtoul(hex8.c_str(), 0, 16);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%lu.%lu.%lu.%lu",
                  v & 0xff, (v >> 8) & 0xff, (v >> 16) & 0xff,
                  (v >> 24) & 0xff);
    return buf;
}

std::string decode_hex_ip6(const std::string& hex32) {
    if (hex32.size() != 32)
        return std::string();
    // Four host-endian 32-bit words -> 16 bytes in network order.
    unsigned char bytes[16];
    for (int g = 0; g < 4; ++g) {
        unsigned long v = std::strtoul(hex32.substr(g * 8, 8).c_str(), 0, 16);
        bytes[g * 4 + 0] = static_cast<unsigned char>(v & 0xff);
        bytes[g * 4 + 1] = static_cast<unsigned char>((v >> 8) & 0xff);
        bytes[g * 4 + 2] = static_cast<unsigned char>((v >> 16) & 0xff);
        bytes[g * 4 + 3] = static_cast<unsigned char>((v >> 24) & 0xff);
    }
    unsigned hextets[8];
    for (int i = 0; i < 8; ++i)
        hextets[i] = (static_cast<unsigned>(bytes[i * 2]) << 8) | bytes[i * 2 + 1];

    // Longest zero run (length >= 2) becomes "::".
    int best_start = -1, best_len = 0;
    for (int i = 0; i < 8;) {
        if (hextets[i] != 0) {
            ++i;
            continue;
        }
        int j = i;
        while (j < 8 && hextets[j] == 0)
            ++j;
        if (j - i > best_len) {
            best_len = j - i;
            best_start = i;
        }
        i = j;
    }
    if (best_len < 2)
        best_start = -1;

    std::string out;
    char buf[8];
    for (int i = 0; i < 8;) {
        if (i == best_start) {
            out += "::"; // the run renders as "::" wherever it sits
            i += best_len;
            if (i >= 8)
                break;
            continue;
        }
        if (!out.empty() && out[out.size() - 1] != ':')
            out += ':';
        std::snprintf(buf, sizeof buf, "%x", hextets[i]);
        out += buf;
        ++i;
    }
    if (out.empty())
        out = "::";
    return out;
}

const char* tcp_state_name(int state) {
    static const char* const names[] = {
        "?",          "ESTABLISHED", "SYN_SENT",  "SYN_RECV",
        "FIN_WAIT1",  "FIN_WAIT2",   "TIME_WAIT", "CLOSE",
        "CLOSE_WAIT", "LAST_ACK",    "LISTEN",    "CLOSING",
        "NEW_SYN_RECV"};
    if (state < 1 || state > 12)
        return "?";
    return names[state];
}

std::vector<SocketEntry> parse_socket_table(const std::string& text,
                                            const std::string& proto,
                                            bool ipv6) {
    std::vector<SocketEntry> entries;
    std::istringstream in(text);
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) { // header
            first = false;
            continue;
        }
        char local_hex[64], remote_hex[64];
        unsigned lport, rport, state, uid;
        unsigned long long inode;
        // sl local:port rem:port st tx:rx tr:tm->when retrnsmt uid timeout inode
        int n = std::sscanf(line.c_str(),
                            " %*d: %63[0-9A-Fa-f]:%x %63[0-9A-Fa-f]:%x %x"
                            " %*[0-9A-Fa-f]:%*[0-9A-Fa-f]"
                            " %*[0-9A-Fa-f]:%*[0-9A-Fa-f] %*x %u %*d %llu",
                            local_hex, &lport, remote_hex, &rport, &state,
                            &uid, &inode);
        if (n != 7)
            continue;
        SocketEntry e;
        e.proto = proto;
        e.local_addr = ipv6 ? decode_hex_ip6(local_hex)
                            : decode_hex_ip4(local_hex);
        e.remote_addr = ipv6 ? decode_hex_ip6(remote_hex)
                             : decode_hex_ip4(remote_hex);
        if (e.local_addr.empty())
            continue;
        e.local_port = static_cast<int>(lport);
        e.remote_port = static_cast<int>(rport);
        e.state = static_cast<int>(state);
        e.uid = static_cast<uid_t>(uid);
        e.inode = inode;
        entries.push_back(e);
    }
    return entries;
}

std::vector<UnixSocket> parse_unix_table(const std::string& text) {
    std::vector<UnixSocket> entries;
    std::istringstream in(text);
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first) {
            first = false;
            continue;
        }
        unsigned type, st;
        unsigned long long inode;
        char path[512];
        path[0] = '\0';
        // Num RefCount Protocol Flags Type St Inode Path
        int n = std::sscanf(line.c_str(),
                            "%*[0-9a-fA-F]: %*x %*x %*x %x %x %llu %511s",
                            &type, &st, &inode, path);
        if (n < 3)
            continue;
        UnixSocket u;
        u.inode = inode;
        u.type = static_cast<int>(type);
        u.path = path;
        entries.push_back(u);
    }
    return entries;
}

std::vector<SocketEntry> read_socket_tables() {
    static const struct {
        const char* file;
        const char* proto;
        bool ipv6;
    } tables[] = {
        {"/proc/net/tcp", "tcp", false},
        {"/proc/net/tcp6", "tcp6", true},
        {"/proc/net/udp", "udp", false},
        {"/proc/net/udp6", "udp6", true},
    };
    std::vector<SocketEntry> all;
    for (size_t i = 0; i < sizeof tables / sizeof tables[0]; ++i) {
        std::string text;
        if (!read_file(tables[i].file, text))
            continue; // e.g. ipv6 disabled
        std::vector<SocketEntry> e =
            parse_socket_table(text, tables[i].proto, tables[i].ipv6);
        all.insert(all.end(), e.begin(), e.end());
    }
    return all;
}

std::vector<UnixSocket> read_unix_table() {
    std::string text;
    if (!read_file("/proc/net/unix", text))
        return std::vector<UnixSocket>();
    return parse_unix_table(text);
}

std::map<unsigned long long, int> map_socket_inodes(
    const std::string& proc_root) {
    std::map<unsigned long long, int> map;
    std::vector<int> pids = list_pids(proc_root);
    for (size_t i = 0; i < pids.size(); ++i) {
        char pidbuf[16];
        std::snprintf(pidbuf, sizeof pidbuf, "%d", pids[i]);
        std::string fd_dir = proc_root + "/" + pidbuf + "/fd";
        std::vector<std::string> fds = list_dir(fd_dir); // empty on EACCES
        for (size_t j = 0; j < fds.size(); ++j) {
            char target[128];
            std::string link = fd_dir + "/" + fds[j];
            ssize_t len = readlink(link.c_str(), target, sizeof target - 1);
            if (len <= 0)
                continue;
            target[len] = '\0';
            unsigned long long inode;
            if (std::sscanf(target, "socket:[%llu]", &inode) == 1 &&
                !map.count(inode))
                map[inode] = pids[i];
        }
    }
    return map;
}

} // namespace tmog
