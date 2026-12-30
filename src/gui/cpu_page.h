#ifndef EVILDOJO_TMOG_GUI_CPU_PAGE_H
#define EVILDOJO_TMOG_GUI_CPU_PAGE_H

#include <QWidget>

#include <vector>

class QGridLayout;
class QLabel;

namespace tmog_gui {

class GraphWidget;
class Sampler;

class CpuPage : public QWidget {
    Q_OBJECT

public:
    explicit CpuPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();

private:
    void build_core_grid();

    Sampler* sampler_;
    QLabel* header_;
    QLabel* detail_;
    GraphWidget* total_graph_;
    QGridLayout* core_grid_;
    std::vector<GraphWidget*> core_graphs_;
};

} // namespace tmog_gui

#endif
