#ifndef EVILDOJO_TMOG_CORE_SETTINGS_H
#define EVILDOJO_TMOG_CORE_SETTINGS_H

#include <map>
#include <string>

namespace tmog {

// Plain key=value settings. The file format: one pair per line, '#'
// comment lines and blanks ignored, whitespace around key and value
// trimmed, values may contain '=' (split happens at the first one).
// Serialization is deterministic (keys sorted), so parse(serialize(s))
// round-trips exactly.
struct Settings {
    std::map<std::string, std::string> values;

    bool has(const std::string& key) const;
    std::string get(const std::string& key, const std::string& def) const;
    long get_int(const std::string& key, long def) const; // def on garbage
    void set(const std::string& key, const std::string& value);
    void set_int(const std::string& key, long value);
};

Settings parse_settings(const std::string& text);
std::string serialize_settings(const Settings& s);

// $XDG_CONFIG_HOME (or ~/.config) + "/evildojo-tmog/settings.conf".
std::string settings_path();

bool load_settings(Settings& out, const std::string& path);
// Creates the immediate parent directory if missing (one level — the
// XDG config dir itself is assumed to exist).
bool save_settings(const Settings& s, const std::string& path);

} // namespace tmog

#endif
