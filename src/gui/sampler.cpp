#include "gui/sampler.h"

namespace tmog_gui {

namespace {

bool ignored_block_device(const std::string& name) {
    // loop/ram/zram are noise; zd* (zvols) would flood a ZFS box.
    return name.compare(0, 4, "loop") == 0 || name.compare(0, 3, "ram") == 0 ||
           name.compare(0, 4, "zram") == 0 || name.compare(0, 2, "zd") == 0;
}

QString human_size(unsigned long long bytes) {
    if (bytes >= 1024ULL * 1024 * 1024 * 1024)
        return QString("%1 TiB").arg(
            bytes / (1024.0 * 1024 * 1024 * 1024), 0, 'f', 1);
    return QString("%1 GiB").arg(bytes / (1024.0 * 1024 * 1024), 0, 'f', 1);
}

} // namespace

Sampler::Sampler(QObject* parent)
    : QObject(parent), cpu_total_pct(0), cpu_kernel_pct(0), hottest_c(0),
      cpu_total_history(kHistoryLen), kernel_history(kHistoryLen),
      mem_history(kHistoryLen), gpu_busy_history(kHistoryLen),
      gpu_vram_history(kHistoryLen), gpu_temp_history(kHistoryLen),
      hottest_history(kHistoryLen), cpu_temp_history(kHistoryLen),
      use_nvml_(false), selected_gpu_(0), has_prev_(false) {
    cpuinfo = tmog::read_cpuinfo();
    sysinfo = tmog::read_system_info();
    init_gpus();
    elapsed_.start();
    connect(&timer_, &QTimer::timeout, this, &Sampler::tick);
}

void Sampler::init_gpus() {
    gpu_names_.clear();
    selected_gpu_ = 0;
    if (nvml_.available()) {
        use_nvml_ = true;
        gpu_names_ = nvml_.device_names();
        return;
    }
    use_nvml_ = false;
    drm_gpus_ = tmog::discover_drm_gpus();
    for (size_t i = 0; i < drm_gpus_.size(); ++i)
        gpu_names_.push_back(drm_gpus_[i].name);
}

void Sampler::set_selected_gpu(int index) {
    if (index < 0 || index >= static_cast<int>(gpu_names_.size()))
        return;
    if (index == selected_gpu_)
        return;
    selected_gpu_ = index;
    if (use_nvml_)
        nvml_.select_device(index);
    gpu_busy_history.clear();
    gpu_vram_history.clear();
    gpu_temp_history.clear();
}

void Sampler::start(int interval_ms) {
    tick(); // establish the baseline immediately, not one interval later
    timer_.start(interval_ms);
}

void Sampler::init_devices(const tmog::DiskSample& ds,
                           const tmog::NetDevSample& ns) {
    std::vector<tmog::BlockDevice> bdevs = tmog::read_block_devices();
    disks.reserve(bdevs.size());
    for (size_t i = 0; i < bdevs.size(); ++i) {
        const tmog::BlockDevice& b = bdevs[i];
        if (b.is_partition || ignored_block_device(b.name))
            continue;
        bool in_stats = false;
        for (size_t j = 0; j < ds.disks.size() && !in_stats; ++j)
            in_stats = ds.disks[j].name == b.name;
        if (!in_stats)
            continue;
        DiskLive d;
        d.name = b.name;
        QString kind = b.rotational == 1
                           ? "hdd"
                           : (b.rotational == 0 ? "ssd" : "disk");
        d.title = QString::fromStdString(b.name);
        if (!b.model.empty())
            d.title += QString(" — %1").arg(QString::fromStdString(b.model));
        d.title += QString("   ·   %1   ·   %2").arg(kind).arg(
            human_size(b.size_bytes));
        disks.push_back(d);
    }

    nets.reserve(ns.interfaces.size());
    for (size_t i = 0; i < ns.interfaces.size(); ++i) {
        if (ns.interfaces[i].name == "lo")
            continue;
        NetLive n;
        n.name = ns.interfaces[i].name;
        nets.push_back(n);
    }
}

void Sampler::tick() {
    double now_s = elapsed_.elapsed() / 1000.0;

    tmog::CpuSample cur = tmog::read_proc_stat();
    std::vector<tmog::ProcessInfo> procs = tmog::read_all_processes();
    mem = tmog::read_meminfo();
    arc = tmog::read_arcstats();
    // composition wants the raw numbers; the fold below rewrites them
    mem_comp = tmog::mem_composition(mem, arc.ok ? arc.size_bytes / 1024 : 0);
    tmog::apply_zfs_arc(mem, arc);
    psi_mem = tmog::read_pressure("memory");
    if (use_nvml_) {
        gpu = nvml_.read();
    } else if (selected_gpu_ >= 0 &&
               selected_gpu_ < static_cast<int>(drm_gpus_.size())) {
        gpu = tmog::read_drm_gpu(drm_gpus_[selected_gpu_]);
    } else {
        gpu = tmog::GpuSample();
    }
    if (gpu.ok) {
        gpu_busy_history.push(gpu.busy_pct);
        gpu_vram_history.push(gpu.vram_pct);
        if (gpu.temp_c > 0)
            gpu_temp_history.push(gpu.temp_c);
    }
    load = tmog::read_loadavg();
    uptime = tmog::read_uptime();
    cpufreq = tmog::read_cpufreq();

    if (core_histories.empty() && !cur.cpus.empty()) {
        core_histories.reserve(cur.cpus.size());
        for (size_t i = 0; i < cur.cpus.size(); ++i)
            core_histories.push_back(tmog::History(kHistoryLen));
    }

    tmog::DiskSample ds = tmog::read_diskstats();
    tmog::NetDevSample ns = tmog::read_net_dev();
    if (disks.empty() && nets.empty())
        init_devices(ds, ns);

    for (size_t i = 0; i < disks.size(); ++i) {
        DiskLive& d = disks[i];
        const tmog::DiskStat* st = 0;
        for (size_t j = 0; j < ds.disks.size() && !st; ++j)
            if (ds.disks[j].name == d.name)
                st = &ds.disks[j];
        if (!st)
            continue; // device vanished: freeze at zero
        d.read_bps = d.read_rt.update(st->sectors_read * 512ULL, now_s);
        d.write_bps = d.write_rt.update(st->sectors_written * 512ULL, now_s);
        // ms of busy time per wall second -> percent
        d.util_pct = d.busy_rt.update(st->ms_io, now_s) / 10.0;
        if (d.util_pct > 100.0)
            d.util_pct = 100.0;
        d.read_history.push(d.read_bps);
        d.write_history.push(d.write_bps);
    }

    std::vector<tmog::NetLink> links = tmog::read_net_links();
    for (size_t i = 0; i < nets.size(); ++i) {
        NetLive& n = nets[i];
        const tmog::NetDevCounters* c = 0;
        for (size_t j = 0; j < ns.interfaces.size() && !c; ++j)
            if (ns.interfaces[j].name == n.name)
                c = &ns.interfaces[j];
        if (!c)
            continue;
        n.rx_bps = n.rx_rt.update(c->rx_bytes, now_s);
        n.tx_bps = n.tx_rt.update(c->tx_bytes, now_s);
        n.rx_total = c->rx_bytes;
        n.tx_total = c->tx_bytes;
        n.rx_history.push(n.rx_bps);
        n.tx_history.push(n.tx_bps);
        for (size_t j = 0; j < links.size(); ++j)
            if (links[j].name == n.name)
                n.link = links[j];
    }

    sensors = tmog::read_hwmon();
    hottest_c = 0;
    for (size_t i = 0; i < sensors.size(); ++i)
        if (sensors[i].kind == 't' && sensors[i].value > hottest_c)
            hottest_c = sensors[i].value;
    cpu_temp = tmog::select_cpu_temp(sensors);
    if (!sensors.empty()) {
        hottest_history.push(hottest_c);
        cpu_temp_history.push(cpu_temp.ok ? cpu_temp.value_c : hottest_c);
    }

    if (has_prev_ && cur.ok && cpu_prev_.ok) {
        cpu_total_pct = tmog::cpu_percent(cpu_prev_.aggregate, cur.aggregate);
        cpu_total_history.push(cpu_total_pct);
        cpu_kernel_pct =
            tmog::cpu_kernel_percent(cpu_prev_.aggregate, cur.aggregate);
        kernel_history.push(cpu_kernel_pct);

        size_t n = cur.cpus.size() < cpu_prev_.cpus.size()
                       ? cur.cpus.size()
                       : cpu_prev_.cpus.size();
        core_pcts.assign(core_histories.size(), 0.0);
        for (size_t i = 0; i < n && i < core_histories.size(); ++i) {
            core_pcts[i] = tmog::cpu_percent(cpu_prev_.cpus[i], cur.cpus[i]);
            core_histories[i].push(core_pcts[i]);
        }

        unsigned long long jiffies_delta =
            cur.aggregate.total() - cpu_prev_.aggregate.total();
        rows = tmog::make_rows(procs_prev_, procs, jiffies_delta);
    }

    if (mem.ok)
        mem_history.push(tmog::mem_used_pct(mem));

    cpu_prev_ = cur;
    procs_prev_.swap(procs);
    has_prev_ = true;
    emit sampled();
}

} // namespace tmog_gui
