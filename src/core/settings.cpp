#include "core/settings.h"

#include "core/fileio.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <sstream>

#include <sys/stat.h>
#include <sys/types.h>

namespace tmog {

bool Settings::has(const std::string& key) const {
    return values.find(key) != values.end();
}

std::string Settings::get(const std::string& key,
                          const std::string& def) const {
    std::map<std::string, std::string>::const_iterator it = values.find(key);
    return it != values.end() ? it->second : def;
}

long Settings::get_int(const std::string& key, long def) const {
    std::map<std::string, std::string>::const_iterator it = values.find(key);
    if (it == values.end() || it->second.empty())
        return def;
    char* end = 0;
    long v = std::strtol(it->second.c_str(), &end, 10);
    return (end && *end == '\0') ? v : def;
}

void Settings::set(const std::string& key, const std::string& value) {
    values[key] = value;
}

void Settings::set_int(const std::string& key, long value) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%ld", value);
    values[key] = buf;
}

Settings parse_settings(const std::string& text) {
    Settings s;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        std::string t = trim(line);
        if (t.empty() || t[0] == '#')
            continue;
        size_t eq = t.find('=');
        if (eq == std::string::npos)
            continue; // not a pair; ignore rather than fail the whole file
        std::string key = trim(t.substr(0, eq));
        if (key.empty())
            continue;
        s.values[key] = trim(t.substr(eq + 1));
    }
    return s;
}

std::string serialize_settings(const Settings& s) {
    std::string out = "# evildojo-tmog settings\n";
    std::map<std::string, std::string>::const_iterator it;
    for (it = s.values.begin(); it != s.values.end(); ++it)
        out += it->first + "=" + it->second + "\n";
    return out;
}

std::string settings_path() {
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    std::string base;
    if (xdg && *xdg) {
        base = xdg;
    } else {
        const char* home = std::getenv("HOME");
        base = std::string(home && *home ? home : ".") + "/.config";
    }
    return base + "/evildojo-tmog/settings.conf";
}

bool load_settings(Settings& out, const std::string& path) {
    std::string text;
    if (!read_file(path, text))
        return false;
    out = parse_settings(text);
    return true;
}

bool save_settings(const Settings& s, const std::string& path) {
    size_t slash = path.find_last_of('/');
    if (slash != std::string::npos && slash > 0) {
        std::string dir = path.substr(0, slash);
        if (mkdir(dir.c_str(), 0755) != 0 && errno != EEXIST)
            return false;
    }
    std::FILE* f = std::fopen(path.c_str(), "w");
    if (!f)
        return false;
    std::string text = serialize_settings(s);
    bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    if (std::fclose(f) != 0)
        ok = false;
    return ok;
}

} // namespace tmog
