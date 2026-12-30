#ifndef EVILDOJO_TMOG_GUI_NET_PAGE_H
#define EVILDOJO_TMOG_GUI_NET_PAGE_H

#include <QWidget>

#include <vector>

class QLabel;
class QVBoxLayout;

namespace tmog_gui {

class GraphWidget;
class Sampler;

// One block per interface (lo excluded): identity line, dual-trace graph
// (rx green / tx amber), live rates + cumulative totals.
class NetPage : public QWidget {
    Q_OBJECT

public:
    explicit NetPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();

private:
    void build_blocks();

    Sampler* sampler_;
    QVBoxLayout* list_;
    std::vector<QLabel*> titles_;
    std::vector<GraphWidget*> graphs_;
    std::vector<QLabel*> stats_;
};

} // namespace tmog_gui

#endif
