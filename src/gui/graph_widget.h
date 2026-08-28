#ifndef EVILDOJO_TMOG_GUI_GRAPH_WIDGET_H
#define EVILDOJO_TMOG_GUI_GRAPH_WIDGET_H

#include "core/history.h"

#include <QWidget>

namespace tmog_gui {

// Scrolling filled line graph over a tmog::History the widget does NOT
// own (the Sampler guarantees pointer stability). Newest sample is pinned
// to the right edge; the window is the history's capacity.
class GraphWidget : public QWidget {
    Q_OBJECT

public:
    explicit GraphWidget(QWidget* parent = 0);

    void set_history(const tmog::History* history);
    void set_max_value(double max_value); // e.g. 100 for percentages
    void set_label(const QString& label); // top-left caption
    void set_compact(bool compact);       // per-core mini mode

protected:
    void paintEvent(QPaintEvent*) override;

private:
    const tmog::History* history_;
    double max_value_;
    QString label_;
    bool compact_;
};

} // namespace tmog_gui

#endif
