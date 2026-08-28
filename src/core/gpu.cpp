#include "core/gpu.h"

#include "core/fileio.h"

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

Nvml::Nvml()
    : tried_(false), ok_(false), lib_(0), dev_(0), shutdown_(0),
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
    if (handle(0, &dev_) != 0) {
        if (shutdown_)
            shutdown_();
        dlclose(lib_);
        lib_ = 0;
        return false;
    }
    char buf[96] = {0};
    if (get_name && get_name(dev_, buf, sizeof buf - 1) == 0)
        name_ = buf;
    ok_ = true;
    return true;
}

GpuSample Nvml::read() {
    GpuSample s;
    if (!available())
        return s;
    struct {
        unsigned int gpu, memory;
    } util = {0, 0};
    if (get_util_(dev_, &util) != 0)
        return s;
    s.ok = true;
    s.busy_pct = util.gpu;
    s.name = name_;
    struct {
        unsigned long long total, free, used;
    } mem = {0, 0, 0};
    if (get_mem_ && get_mem_(dev_, &mem) == 0 && mem.total)
        s.vram_pct = 100.0 * static_cast<double>(mem.used) /
                     static_cast<double>(mem.total);
    unsigned int v = 0;
    if (get_temp_ && get_temp_(dev_, 0 /* GPU sensor */, &v) == 0)
        s.temp_c = v;
    if (get_power_ && get_power_(dev_, &v) == 0)
        s.power_w = v / 1000.0;
    if (get_plimit_ && get_plimit_(dev_, &v) == 0)
        s.power_limit_w = v / 1000.0;
    if (get_clock_ && get_clock_(dev_, 0 /* graphics clock */, &v) == 0)
        s.clock_mhz = static_cast<int>(v);
    return s;
}

} // namespace tmog
