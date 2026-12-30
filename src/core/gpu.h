#ifndef EVILDOJO_TMOG_CORE_GPU_H
#define EVILDOJO_TMOG_CORE_GPU_H

#include <string>
#include <vector>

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

// One GPU reading (from NVML or Linux DRM sysfs).
struct GpuSample {
    bool ok; // utilization or card metrics were readable
    std::string name;
    std::string source; // "NVML", "DRM", or ""
    double busy_pct, vram_pct, mem_busy_pct, temp_c, power_w, power_limit_w;
    double vram_used_mb, vram_total_mb;
    int clock_mhz;

    GpuSample()
        : ok(false), busy_pct(0), vram_pct(0), mem_busy_pct(0), temp_c(0),
          power_w(0), power_limit_w(0), vram_used_mb(0), vram_total_mb(0),
          clock_mhz(0) {}
};

// Linux DRM sysfs GPU descriptor (/sys/class/drm/cardN/device).
struct DrmGpuInfo {
    std::string card;        // e.g. "card0"
    std::string device_path; // e.g. "/sys/class/drm/card0/device"
    std::string name;        // friendly label (vendor + device id or card)
    std::string vendor_id;   // e.g. "0x1002" (AMD), "0x8086" (Intel), "0x10de"
};

std::string drm_vendor_name(const std::string& vendor_hex);
std::vector<DrmGpuInfo> discover_drm_gpus(
    const std::string& root = "/sys/class/drm");
GpuSample read_drm_gpu(const DrmGpuInfo& info);

// dlopen("libnvidia-ml.so.1") wrapper -- no link-time NVML dependency,
// so the binary still builds and runs on boxes without the driver.
class Nvml {
public:
    Nvml();
    ~Nvml();

    bool available(); // lazy init on first call
    int device_count();
    int selected_device() const { return selected_; }
    std::vector<std::string> device_names();
    bool select_device(int index);
    GpuSample read();

private:
    Nvml(const Nvml&);            // not copyable: owns the dl handle
    Nvml& operator=(const Nvml&);

    typedef int (*FnVoid)();
    typedef int (*FnCount)(unsigned int*);
    typedef int (*FnHandle)(unsigned int, void**);
    typedef int (*FnName)(void*, char*, unsigned int);
    typedef int (*FnPtrArg)(void*, void*);
    typedef int (*FnUintOut)(void*, unsigned int*);
    typedef int (*FnEnumUintOut)(void*, int, unsigned int*);

    bool tried_, ok_;
    void* lib_;
    int selected_;
    std::vector<void*> devs_;
    std::vector<std::string> names_;
    FnVoid shutdown_;
    FnPtrArg get_util_, get_mem_;
    FnEnumUintOut get_temp_, get_clock_;
    FnUintOut get_power_, get_plimit_;
};

} // namespace tmog

#endif
