#ifndef EVILDOJO_TMOG_GUI_DISK_PAGE_H
#define EVILDOJO_TMOG_GUI_DISK_PAGE_H

#include <QWidget>

#include <vector>

class QLabel;
class QVBoxLayout;

namespace tmog_gui {

class GraphWidget;
class Sampler;

// One block per physical disk: title, dual-trace graph (read green /
// write amber), live rates + utilization line.
class DiskPage : public QWidget {
    Q_OBJECT

public:
    explicit DiskPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();

private:
    void build_blocks();

    Sampler* sampler_;
    QVBoxLayout* list_;
    std::vector<GraphWidget*> graphs_;
    std::vector<QLabel*> stats_;
};

} // namespace tmog_gui

#endif
