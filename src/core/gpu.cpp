#include "core/gpu.h"

#include "core/fileio.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <vector>

#include <dlfcn.h>

namespace tmog {

NvidiaInfo parse_nvidia_information(const std::string& text) {
    NvidiaInfo info;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (line.compare(0, 6, "Model:") == 0) {
            info.model = trim(line.substr(6));
            info.ok = !info.model.empty();
            return info;
        }
    }
    return info;
}

NvidiaInfo read_nvidia_info(const std::string& root) {
    std::vector<std::string> gpus = list_dir(root);
    for (size_t i = 0; i < gpus.size(); ++i) {
        std::string text;
        if (!read_file(root + "/" + gpus[i] + "/information", text))
            continue;
        NvidiaInfo info = parse_nvidia_information(text);
        if (info.ok)
            return info;
    }
    return NvidiaInfo();
}

namespace {

bool is_drm_card_name(const std::string& name) {
    if (name.compare(0, 4, "card") != 0 || name.size() <= 4)
        return false;
    for (size_t i = 4; i < name.size(); ++i)
        if (name[i] < '0' || name[i] > '9')
            return false;
    return true;
}

// dlsym through a void* intermediary; the cast to a function pointer is
// the POSIX-sanctioned pattern.
template <typename Fn>
Fn sym(void* lib, const char* name) {
    union {
        void* obj;
        Fn fn;
    } u;
    u.obj = dlsym(lib, name);
    return u.fn;
}

} // namespace

std::string drm_vendor_name(const std::string& vendor_hex) {
    std::string v = trim(vendor_hex);
    if (v == "0x1002" || v == "1002")
        return "AMD";
    if (v == "0x8086" || v == "8086")
        return "Intel";
    if (v == "0x10de" || v == "10de")
        return "NVIDIA";
    return "GPU";
}

std::vector<DrmGpuInfo> discover_drm_gpus(const std::string& root) {
    std::vector<DrmGpuInfo> out;
    std::vector<std::string> entries = list_dir(root);
    std::sort(entries.begin(), entries.end());
    for (size_t i = 0; i < entries.size(); ++i) {
        if (!is_drm_card_name(entries[i]))
            continue;
        std::string dev = root + "/" + entries[i] + "/device";
        std::string vendor, dev_id;
        read_file(dev + "/vendor", vendor);
        read_file(dev + "/device", dev_id);
        vendor = trim(vendor);
        dev_id = trim(dev_id);
        if (vendor.empty() && dev_id.empty())
            continue;
        DrmGpuInfo info;
        info.card = entries[i];
        info.device_path = dev;
        info.vendor_id = vendor;
        std::string vname = drm_vendor_name(vendor);
        info.name = vname + " Graphics (" + entries[i];
        if (!dev_id.empty())
            info.name += " · " + dev_id;
        info.name += ")";
        out.push_back(info);
    }
    return out;
}

GpuSample read_drm_gpu(const DrmGpuInfo& info) {
    GpuSample s;
    if (info.device_path.empty())
        return s;
    s.name = info.name;
    s.source = "DRM";

    unsigned long long val = 0;
    if (read_ull_file(info.device_path + "/gpu_busy_percent", val)) {
        s.busy_pct = val > 100 ? 100.0 : static_cast<double>(val);
        s.ok = true;
    }

    unsigned long long used = 0, total = 0;
    if (read_ull_file(info.device_path + "/mem_info_vram_used", used) &&
        read_ull_file(info.device_path + "/mem_info_vram_total", total) &&
        total > 0) {
        s.vram_used_mb = static_cast<double>(used) / (1024.0 * 1024.0);
        s.vram_total_mb = static_cast<double>(total) / (1024.0 * 1024.0);
        s.vram_pct =
            100.0 * static_cast<double>(used) / static_cast<double>(total);
        s.ok = true;
    }

    std::vector<std::string> hwmons = list_dir(info.device_path + "/hwmon");
    for (size_t i = 0; i < hwmons.size(); ++i) {
        std::string hdir = info.device_path + "/hwmon/" + hwmons[i];
        if (s.temp_c == 0.0 && read_ull_file(hdir + "/temp1_input", val) &&
            val > 0) {
            s.temp_c = static_cast<double>(val) / 1000.0;
            s.ok = true;
        }
        if (s.power_w == 0.0 && read_ull_file(hdir + "/power1_average", val) &&
            val > 0) {
            s.power_w = static_cast<double>(val) / 1000000.0;
        }
        if (s.power_limit_w == 0.0 &&
            read_ull_file(hdir + "/power1_cap", val) && val > 0) {
            s.power_limit_w = static_cast<double>(val) / 1000000.0;
        }
        if (s.clock_mhz == 0 && read_ull_file(hdir + "/freq1_input", val) &&
            val > 0) {
            s.clock_mhz = static_cast<int>(val / 1000000ULL);
        }
    }
    return s;
}

Nvml::Nvml()
    : tried_(false), ok_(false), lib_(0), selected_(0), shutdown_(0),
      get_util_(0), get_mem_(0), get_temp_(0), get_clock_(0), get_power_(0),
      get_plimit_(0) {}

Nvml::~Nvml() {
    if (ok_ && shutdown_)
        shutdown_();
    if (lib_)
        dlclose(lib_);
}

bool Nvml::available() {
    if (tried_)
        return ok_;
    tried_ = true;

    lib_ = dlopen("libnvidia-ml.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (!lib_)
        return false;

    FnVoid init = sym<FnVoid>(lib_, "nvmlInit_v2");
    if (!init)
        init = sym<FnVoid>(lib_, "nvmlInit");
    FnCount get_count = sym<FnCount>(lib_, "nvmlDeviceGetCount_v2");
    if (!get_count)
        get_count = sym<FnCount>(lib_, "nvmlDeviceGetCount");
    FnHandle handle = sym<FnHandle>(lib_, "nvmlDeviceGetHandleByIndex_v2");
    if (!handle)
        handle = sym<FnHandle>(lib_, "nvmlDeviceGetHandleByIndex");
    shutdown_ = sym<FnVoid>(lib_, "nvmlShutdown");
    get_util_ = sym<FnPtrArg>(lib_, "nvmlDeviceGetUtilizationRates");
    get_mem_ = sym<FnPtrArg>(lib_, "nvmlDeviceGetMemoryInfo");
    get_temp_ = sym<FnEnumUintOut>(lib_, "nvmlDeviceGetTemperature");
    get_clock_ = sym<FnEnumUintOut>(lib_, "nvmlDeviceGetClockInfo");
    get_power_ = sym<FnUintOut>(lib_, "nvmlDeviceGetPowerUsage");
    get_plimit_ = sym<FnUintOut>(lib_, "nvmlDeviceGetPowerManagementLimit");
    FnName get_name = sym<FnName>(lib_, "nvmlDeviceGetName");

    if (!init || !handle || !get_util_ || init() != 0) {
        dlclose(lib_);
        lib_ = 0;
        return false;
    }

    unsigned int count = 1;
    if (get_count && get_count(&count) != 0)
        count = 1;
    if (count > 16)
        count = 16;

    for (unsigned int i = 0; i < count; ++i) {
        void* dev = 0;
        if (handle(i, &dev) != 0)
            continue;
        char buf[96] = {0};
        std::string nm = "NVIDIA GPU";
        if (get_name && get_name(dev, buf, sizeof buf - 1) == 0 && buf[0])
            nm = buf;
        devs_.push_back(dev);
        names_.push_back(nm);
    }

    if (devs_.empty()) {
        if (shutdown_)
            shutdown_();
        dlclose(lib_);
        lib_ = 0;
        return false;
    }
    selected_ = 0;
    ok_ = true;
    return true;
}

int Nvml::device_count() {
    if (!available())
        return 0;
    return static_cast<int>(devs_.size());
}

std::vector<std::string> Nvml::device_names() {
    if (!available())
        return std::vector<std::string>();
    return names_;
}

bool Nvml::select_device(int index) {
    if (!available())
        return false;
    if (index < 0 || index >= static_cast<int>(devs_.size()))
        return false;
    selected_ = index;
    return true;
}

GpuSample Nvml::read() {
    GpuSample s;
    if (!available() || devs_.empty())
        return s;
    void* dev = devs_[selected_];
    struct {
        unsigned int gpu, memory;
    } util = {0, 0};
    if (get_util_(dev, &util) != 0)
        return s;
    s.ok = true;
    s.source = "NVML";
    s.busy_pct = util.gpu;
    s.mem_busy_pct = util.memory;
    s.name = names_[selected_];
    struct {
        unsigned long long total, free, used;
    } mem = {0, 0, 0};
    if (get_mem_ && get_mem_(dev, &mem) == 0 && mem.total) {
        s.vram_used_mb = static_cast<double>(mem.used) / (1024.0 * 1024.0);
        s.vram_total_mb = static_cast<double>(mem.total) / (1024.0 * 1024.0);
        s.vram_pct = 100.0 * static_cast<double>(mem.used) /
                     static_cast<double>(mem.total);
    }
    unsigned int v = 0;
    if (get_temp_ && get_temp_(dev, 0 /* GPU sensor */, &v) == 0)
        s.temp_c = v;
    if (get_power_ && get_power_(dev, &v) == 0)
        s.power_w = v / 1000.0;
    if (get_plimit_ && get_plimit_(dev, &v) == 0)
        s.power_limit_w = v / 1000.0;
    if (get_clock_ && get_clock_(dev, 0 /* graphics clock */, &v) == 0)
        s.clock_mhz = static_cast<int>(v);
    return s;
}

} // namespace tmog
