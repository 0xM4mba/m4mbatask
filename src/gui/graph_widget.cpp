#include "gui/graph_widget.h"

#include "gui/theme.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

namespace tmog_gui {

GraphWidget::GraphWidget(QWidget* parent)
    : QWidget(parent), history_(0), history2_(0), max_value_(100.0),
      autoscale_(false), autoscale_floor_(1.0), unit_(Percent),
      show_value_(true), compact_(false) {
    setMinimumHeight(120);
}

void GraphWidget::set_history(const tmog::History* history) {
    history_ = history;
}

void GraphWidget::set_history2(const tmog::History* history) {
    history2_ = history;
}

void GraphWidget::set_accent(const QColor& color) { accent_override_ = color; }

void GraphWidget::set_max_value(double max_value) {
    max_value_ = max_value > 0 ? max_value : 1.0;
    autoscale_ = false;
}

void GraphWidget::set_autoscale(double floor) {
    autoscale_ = true;
    autoscale_floor_ = floor > 0 ? floor : 1.0;
}

void GraphWidget::set_unit(Unit unit) { unit_ = unit; }

void GraphWidget::set_show_value(bool show) { show_value_ = show; }

void GraphWidget::set_label(const QString& label) { label_ = label; }

void GraphWidget::set_compact(bool compact) {
    compact_ = compact;
    setMinimumHeight(compact ? 44 : 120);
}

QString GraphWidget::format_value(double v) const {
    switch (unit_) {
    case Percent:
        return QString::number(v, 'f', compact_ ? 0 : 1) + "%";
    case Celsius:
        return QString::number(v, 'f', 1) + " °C";
    case BytesPerSec:
        if (v >= 1024.0 * 1024 * 1024)
            return QString::number(v / (1024.0 * 1024 * 1024), 'f', 1) +
                   " GiB/s";
        if (v >= 1024.0 * 1024)
            return QString::number(v / (1024.0 * 1024), 'f', 1) + " MiB/s";
        return QString::number(v / 1024.0, 'f', 1) + " KiB/s";
    }
    return QString();
}

void GraphWidget::draw_series(QPainter& p, const QRectF& r,
                              const tmog::History* h, const QColor& color,
                              double max_val, bool fill) {
    if (!h || h->empty())
        return;
    std::vector<double> v = h->to_vector();
    size_t cap = h->capacity();
    size_t n = v.size();
    double w = r.width(), hh = r.height();
    double denom = cap > 1 ? static_cast<double>(cap - 1) : 1.0;

    QPainterPath line;
    for (size_t i = 0; i < n; ++i) {
        // newest at the right edge; the trace slides in from the right
        double x = r.left() + w * (cap - 1 - (n - 1 - i)) / denom;
        double frac = v[i] / max_val;
        if (frac > 1.0)
            frac = 1.0;
        double y = r.top() + hh * (1.0 - frac);
        if (i == 0)
            line.moveTo(x, y);
        else
            line.lineTo(x, y);
    }

    if (fill) {
        QPainterPath area(line);
        area.lineTo(r.right(), r.bottom());
        area.lineTo(line.elementAt(0).x, r.bottom());
        area.closeSubpath();
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        QColor top = color;
        top.setAlpha(70);
        QColor bottom = color;
        bottom.setAlpha(0);
        g.setColorAt(0, top);
        g.setColorAt(1, bottom);
        p.fillPath(area, g);
    }

    // the TMOG bloom: wide low-alpha passes under the crisp core line
    double core_w = compact_ ? 1.0 : 2.0;
    QColor halo = color;
    halo.setAlpha(26);
    p.setPen(QPen(halo, core_w * 4.5, Qt::SolidLine, Qt::RoundCap,
                  Qt::RoundJoin));
    p.drawPath(line);
    halo.setAlpha(60);
    p.setPen(QPen(halo, core_w * 2.4, Qt::SolidLine, Qt::RoundCap,
                  Qt::RoundJoin));
    p.drawPath(line);
    p.setPen(QPen(color, core_w));
    p.drawPath(line);
}

void GraphWidget::paintEvent(QPaintEvent*) {
    const Theme& t = theme();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.fillRect(r, t.base);

    p.setPen(t.grid);
    for (int i = 1; i <= 3; ++i) {
        qreal y = r.top() + r.height() * i / 4.0;
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
    }

    double max_val = max_value_;
    if (autoscale_) {
        max_val = autoscale_floor_;
        if (history_ && !history_->empty() && history_->max() > max_val)
            max_val = history_->max();
        if (history2_ && !history2_->empty() && history2_->max() > max_val)
            max_val = history2_->max();
        max_val *= 1.05; // headroom so peaks are not clipped flat
    }

    draw_series(p, r, history2_, t.accent2, max_val, true); // write / tx
    draw_series(p, r, history_,
                accent_override_.isValid() ? accent_override_ : t.accent,
                max_val, true);

    if (show_value_ && history_ && !history_->empty()) {
        p.setPen(t.text);
        QFont f = p.font();
        f.setPointSize(compact_ ? 8 : 11);
        f.setBold(!compact_);
        p.setFont(f);
        p.drawText(r.adjusted(0, 2, -6, 0), Qt::AlignTop | Qt::AlignRight,
                   format_value(history_->latest()));
    }

    if (!label_.isEmpty()) {
        p.setPen(t.muted);
        QFont f = p.font();
        f.setPointSize(compact_ ? 8 : 10);
        f.setBold(false);
        p.setFont(f);
        p.drawText(QRectF(r).adjusted(6, 2, 0, 0),
                   Qt::AlignTop | Qt::AlignLeft, label_);
    }

    p.setPen(t.border);
    p.setBrush(Qt::NoBrush);
    p.drawRect(r);
}

} // namespace tmog_gui
