#ifndef EVILDOJO_TMOG_CORE_ARCSTATS_H
#define EVILDOJO_TMOG_CORE_ARCSTATS_H

#include "core/meminfo.h"

#include <string>

namespace tmog {

// ZFS ARC counters from /proc/spl/kstat/zfs/arcstats. The kernel's
// MemAvailable does NOT treat ARC as reclaimable, so a ZFS box looks
// nearly out of memory to naive readers while most of it is cache.
struct ArcStats {
    bool ok; // false when the box has no ZFS
    unsigned long long size_bytes;  // current ARC size
    unsigned long long c_min_bytes; // floor the ARC will not shrink below

    ArcStats() : ok(false), size_bytes(0), c_min_bytes(0) {}
};

ArcStats parse_arcstats(const std::string& text);
ArcStats read_arcstats();

// Fold the reclaimable ARC (size - c_min) into available and cached, the
// same way btop's zfs_arc_cached view does. No-op when either side is
// not ok. available is clamped to total.
void apply_zfs_arc(MemInfo& m, const ArcStats& a);

} // namespace tmog

#endif
