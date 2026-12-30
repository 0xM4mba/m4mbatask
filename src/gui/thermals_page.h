#ifndef EVILDOJO_TMOG_GUI_THERMALS_PAGE_H
#define EVILDOJO_TMOG_GUI_THERMALS_PAGE_H

#include <QWidget>

#include <vector>

class QGridLayout;
class QLabel;

namespace tmog_gui {

class GraphWidget;
class Sampler;

// Hottest-sensor trend graph + every hwmon reading grouped by chip.
class ThermalsPage : public QWidget {
    Q_OBJECT

public:
    explicit ThermalsPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();

private:
    void build_rows();

    Sampler* sampler_;
    GraphWidget* graph_;
    QGridLayout* grid_;
    std::vector<QLabel*> values_; // parallel to sampler_->sensors
};

} // namespace tmog_gui

#endif
