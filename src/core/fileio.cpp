#include "core/fileio.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <dirent.h>
#include <sys/stat.h>

namespace tmog {

bool read_file(const std::string& path, std::string& out) {
    out.clear();
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f)
        return false;
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        out.append(buf, n);
    bool ok = std::ferror(f) == 0;
    std::fclose(f);
    if (!ok)
        out.clear();
    return ok;
}

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    size_t a = s.find_first_not_of(ws);
    if (a == std::string::npos)
        return std::string();
    size_t b = s.find_last_not_of(ws);
    return s.substr(a, b - a + 1);
}

bool read_file_trim(const std::string& path, std::string& out) {
    std::string raw;
    if (!read_file(path, raw))
        return false;
    out = trim(raw);
    return true;
}

bool read_ull_file(const std::string& path, unsigned long long& out) {
    std::string s;
    if (!read_file_trim(path, s) || s.empty())
        return false;
    char* end = 0;
    unsigned long long v = std::strtoull(s.c_str(), &end, 10);
    if (end == s.c_str())
        return false;
    out = v;
    return true;
}

bool read_ll_file(const std::string& path, long long& out) {
    std::string s;
    if (!read_file_trim(path, s) || s.empty())
        return false;
    char* end = 0;
    long long v = std::strtoll(s.c_str(), &end, 10);
    if (end == s.c_str())
        return false;
    out = v;
    return true;
}

std::vector<std::string> list_dir(const std::string& path) {
    std::vector<std::string> names;
    DIR* d = opendir(path.c_str());
    if (!d)
        return names;
    for (dirent* e = readdir(d); e; e = readdir(d)) {
        if (std::strcmp(e->d_name, ".") == 0 || std::strcmp(e->d_name, "..") == 0)
            continue;
        names.push_back(e->d_name);
    }
    closedir(d);
    std::sort(names.begin(), names.end());
    return names;
}

bool path_exists(const std::string& path) {
    struct stat st;
    return lstat(path.c_str(), &st) == 0;
}

} // namespace tmog
