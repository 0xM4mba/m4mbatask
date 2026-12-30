#ifndef EVILDOJO_TMOG_GUI_GRAPH_WIDGET_H
#define EVILDOJO_TMOG_GUI_GRAPH_WIDGET_H

#include "core/history.h"

#include <QColor>
#include <QWidget>

namespace tmog_gui {

// Scrolling filled line graph over one or two tmog::History series the
// widget does NOT own (the Sampler guarantees pointer stability). Newest
// sample is pinned to the right edge; the window is the capacity.
class GraphWidget : public QWidget {
    Q_OBJECT

public:
    enum Unit { Percent, BytesPerSec, Celsius };

    explicit GraphWidget(QWidget* parent = 0);

    void set_history(const tmog::History* history);   // primary (green)
    void set_history2(const tmog::History* history);  // secondary (amber)
    void set_accent(const QColor& color);             // fixed primary color
                                                      // (else theme accent)
    void set_max_value(double max_value);             // fixed scale
    void set_autoscale(double floor);                 // data-driven scale
    void set_unit(Unit unit);                         // value text format
    void set_show_value(bool show);
    void set_label(const QString& label);             // top-left caption
    void set_compact(bool compact);                   // per-core mini mode

protected:
    void paintEvent(QPaintEvent*) override;

private:
    void draw_series(QPainter& p, const QRectF& r, const tmog::History* h,
                     const QColor& color, double max_val, bool fill);
    QString format_value(double v) const;

    const tmog::History* history_;
    const tmog::History* history2_;
    QColor accent_override_; // invalid = follow the theme

    double max_value_;
    bool autoscale_;
    double autoscale_floor_;
    Unit unit_;
    bool show_value_;
    QString label_;
    bool compact_;
};

} // namespace tmog_gui

#endif
