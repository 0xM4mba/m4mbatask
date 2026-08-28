#ifndef EVILDOJO_TMOG_CORE_GPU_H
#define EVILDOJO_TMOG_CORE_GPU_H

#include <string>

namespace tmog {

// Static facts from /proc/driver/nvidia/gpus/<pci>/information (world-
// readable with the proprietary driver; card0 sysfs exposes nothing).
struct NvidiaInfo {
    bool ok;
    std::string model;

    NvidiaInfo() : ok(false) {}
};

NvidiaInfo parse_nvidia_information(const std::string& text);
// First GPU directory under root.
NvidiaInfo read_nvidia_info(
    const std::string& root = "/proc/driver/nvidia/gpus");

// One NVML reading. Live-only: NVML is an ioctl API, there is no text
// to fixture-parse. Missing library/driver -> ok stays false.
struct GpuSample {
    bool ok; // utilization was readable (the headline metric)
    std::string name;
    double busy_pct, vram_pct, temp_c, power_w, power_limit_w;
    int clock_mhz;

    GpuSample()
        : ok(false), busy_pct(0), vram_pct(0), temp_c(0), power_w(0),
          power_limit_w(0), clock_mhz(0) {}
};

// dlopen("libnvidia-ml.so.1") wrapper -- no link-time NVML dependency,
// so the binary still builds and runs on boxes without the driver.
class Nvml {
public:
    Nvml();
    ~Nvml();

    bool available(); // lazy init on first call
    GpuSample read();

private:
    Nvml(const Nvml&);            // not copyable: owns the dl handle
    Nvml& operator=(const Nvml&);

    typedef int (*FnVoid)();
    typedef int (*FnHandle)(unsigned int, void**);
    typedef int (*FnName)(void*, char*, unsigned int);
    typedef int (*FnPtrArg)(void*, void*);
    typedef int (*FnUintOut)(void*, unsigned int*);
    typedef int (*FnEnumUintOut)(void*, int, unsigned int*);

    bool tried_, ok_;
    void* lib_;
    void* dev_;
    std::string name_;
    FnVoid shutdown_;
    FnPtrArg get_util_, get_mem_;
    FnEnumUintOut get_temp_, get_clock_;
    FnUintOut get_power_, get_plimit_;
};

} // namespace tmog

#endif
