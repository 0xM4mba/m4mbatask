#include "core/cpuinfo.h"

#include "core/fileio.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>
#include <utility>

namespace tmog {

namespace {

// "key       : value" -> (trimmed key, trimmed value)
bool split_field(const std::string& line, std::string& key, std::string& val) {
    size_t colon = line.find(':');
    if (colon == std::string::npos)
        return false;
    key = trim(line.substr(0, colon));
    val = trim(line.substr(colon + 1));
    return !key.empty();
}

} // namespace

CpuInfo parse_cpuinfo(const std::string& text) {
    CpuInfo info;
    std::istringstream in(text);
    std::string line, key, val;
    std::set<int> phys_ids;
    std::set<std::pair<int, int> > cores; // (physical id, core id)
    int cur_phys = 0;
    double mhz_sum = 0;
    int mhz_count = 0;

    while (std::getline(in, line)) {
        if (!split_field(line, key, val))
            continue;
        if (key == "processor") {
            ++info.logical_cpus;
            cur_phys = 0; // reset per block; "physical id" follows if present
        } else if (key == "model name") {
            if (info.model_name.empty())
                info.model_name = val;
        } else if (key == "cpu MHz") {
            mhz_sum += std::atof(val.c_str());
            ++mhz_count;
        } else if (key == "physical id") {
            cur_phys = std::atoi(val.c_str());
            phys_ids.insert(cur_phys);
        } else if (key == "core id") {
            cores.insert(std::make_pair(cur_phys, std::atoi(val.c_str())));
        }
    }

    if (info.logical_cpus == 0)
        return CpuInfo();
    info.sockets = phys_ids.empty() ? 1 : static_cast<int>(phys_ids.size());
    info.physical_cores = cores.empty() ? info.logical_cpus
                                        : static_cast<int>(cores.size());
    info.mhz_avg = mhz_count ? mhz_sum / mhz_count : 0.0;
    info.ok = true;
    return info;
}

CpuInfo read_cpuinfo() {
    std::string text;
    if (!read_file("/proc/cpuinfo", text))
        return CpuInfo();
    return parse_cpuinfo(text);
}

CpuFreq read_cpufreq(const std::string& cpu_root) {
    CpuFreq f;
    std::vector<std::string> entries = list_dir(cpu_root);
    unsigned long long cur_sum = 0;
    int cur_count = 0;
    bool got_static = false;

    for (size_t i = 0; i < entries.size(); ++i) {
        const std::string& name = entries[i];
        if (name.compare(0, 3, "cpu") != 0 || name.size() < 4 ||
            !std::isdigit(static_cast<unsigned char>(name[3])))
            continue;
        std::string cf = cpu_root + "/" + name + "/cpufreq";
        if (!path_exists(cf))
            continue;
        f.ok = true;

        unsigned long long v;
        if (read_ull_file(cf + "/scaling_cur_freq", v)) {
            cur_sum += v;
            ++cur_count;
        }
        if (!got_static) {
            // policy values are per-cpu but uniform on this class of box;
            // take them from the first cpu that has them.
            read_ull_file(cf + "/base_frequency", f.base_khz);
            read_ull_file(cf + "/cpuinfo_min_freq", f.min_khz);
            read_ull_file(cf + "/cpuinfo_max_freq", f.max_khz);
            read_file_trim(cf + "/scaling_governor", f.governor);
            read_file_trim(cf + "/scaling_driver", f.driver);
            got_static = true;
        }
    }
    if (cur_count)
        f.cur_khz_avg = cur_sum / cur_count;
    return f;
}

} // namespace tmog
