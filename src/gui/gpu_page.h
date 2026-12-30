#ifndef EVILDOJO_TMOG_GUI_GPU_PAGE_H
#define EVILDOJO_TMOG_GUI_GPU_PAGE_H

#include <QWidget>

class QComboBox;
class QLabel;

namespace tmog_gui {

class GraphWidget;
class Sampler;
class SegmentBar;

class GpuPage : public QWidget {
    Q_OBJECT

public:
    explicit GpuPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();
    void on_gpu_selected(int index);

private:
    Sampler* sampler_;
    QLabel* title_;
    QComboBox* gpu_picker_;
    QLabel* badge_;
    GraphWidget* load_graph_;
    GraphWidget* temp_graph_;
    SegmentBar* busy_bar_;
    SegmentBar* vram_bar_;
    QLabel* busy_val_;
    QLabel* vram_val_;
    QLabel* clock_val_;
    QLabel* power_val_;
    QLabel* temp_val_;
    QLabel* detail_;
};

} // namespace tmog_gui

#endif
