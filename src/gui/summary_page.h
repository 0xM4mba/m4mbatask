#ifndef EVILDOJO_TMOG_GUI_SUMMARY_PAGE_H
#define EVILDOJO_TMOG_GUI_SUMMARY_PAGE_H

#include <QWidget>

class QLabel;
class QTableWidget;

namespace tmog_gui {

class Card;
class GraphWidget;
class OverviewGraph; // triple-trace dual-axis graph, summary_page.cpp
class Sampler;
class SegmentBar;

// The tmog.org Summary layout: gauge cluster + CPU overview + top
// processes, a full-width memory row, then mini panels (Disks, Network,
// Energy / GPU, Thermals). NPU omitted: none on this box.
class SummaryPage : public QWidget {
    Q_OBJECT

public:
    explicit SummaryPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();

private:
    Sampler* sampler_;

    SegmentBar *g_cpu_, *g_clock_, *g_temp_, *g_gpu_;
    QLabel *v_cpu_, *v_clock_, *v_temp_, *v_gpu_;

    Card* overview_card_;
    OverviewGraph* overview_;
    QLabel* overview_right_;

    Card* procs_card_;
    QTableWidget* procs_;

    Card* mem_card_;
    SegmentBar* mem_bar_;
    QLabel* mem_bar_val_;
    GraphWidget* mem_graph_;
    QLabel *mem_avail_, *mem_cached_, *mem_swap_;

    Card *disk_card_, *net_card_, *energy_card_, *gpu_card_, *thermal_card_;
    QLabel *disk_line_, *net_line_, *energy_line_, *gpu_line_,
        *thermal_line_;
    SegmentBar *disk_strip_, *net_strip_, *energy_strip_, *gpu_strip_,
        *thermal_strip_;

    double net_peak_bps_; // rolling scale for the network strip
};

} // namespace tmog_gui

#endif
