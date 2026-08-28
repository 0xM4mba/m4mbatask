#ifndef EVILDOJO_TMOG_GUI_FORMAT_H
#define EVILDOJO_TMOG_GUI_FORMAT_H

#include <QString>

namespace tmog_gui {

inline QString human_rate(double bps) {
    if (bps >= 1024.0 * 1024 * 1024)
        return QString("%1 GiB/s").arg(bps / (1024.0 * 1024 * 1024), 0, 'f', 1);
    if (bps >= 1024.0 * 1024)
        return QString("%1 MiB/s").arg(bps / (1024.0 * 1024), 0, 'f', 1);
    return QString("%1 KiB/s").arg(bps / 1024.0, 0, 'f', 1);
}

inline QString human_total(unsigned long long bytes) {
    if (bytes >= 1024ULL * 1024 * 1024 * 1024)
        return QString("%1 TiB").arg(
            bytes / (1024.0 * 1024 * 1024 * 1024), 0, 'f', 2);
    if (bytes >= 1024ULL * 1024 * 1024)
        return QString("%1 GiB").arg(bytes / (1024.0 * 1024 * 1024), 0, 'f', 2);
    return QString("%1 MiB").arg(bytes / (1024.0 * 1024), 0, 'f', 1);
}

} // namespace tmog_gui

#endif
