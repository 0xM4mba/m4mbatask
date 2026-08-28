#include "gui/graph_widget.h"

#include "gui/theme.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

namespace tmog_gui {

GraphWidget::GraphWidget(QWidget* parent)
    : QWidget(parent), history_(0), max_value_(100.0), compact_(false) {
    setMinimumHeight(120);
}

void GraphWidget::set_history(const tmog::History* history) {
    history_ = history;
}

void GraphWidget::set_max_value(double max_value) {
    max_value_ = max_value > 0 ? max_value : 1.0;
}

void GraphWidget::set_label(const QString& label) { label_ = label; }

void GraphWidget::set_compact(bool compact) {
    compact_ = compact;
    setMinimumHeight(compact ? 44 : 120);
}

void GraphWidget::paintEvent(QPaintEvent*) {
    const Theme& t = theme();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.fillRect(r, t.base);

    // horizontal grid at quarters
    p.setPen(t.grid);
    for (int i = 1; i <= 3; ++i) {
        qreal y = r.top() + r.height() * i / 4.0;
        p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
    }

    if (history_ && !history_->empty()) {
        std::vector<double> v = history_->to_vector();
        size_t cap = history_->capacity();
        size_t n = v.size();
        double w = r.width(), h = r.height();
        double denom = cap > 1 ? static_cast<double>(cap - 1) : 1.0;

        QPainterPath line;
        for (size_t i = 0; i < n; ++i) {
            // newest at the right edge; the trace slides in from the right
            double x = r.left() + w * (cap - 1 - (n - 1 - i)) / denom;
            double frac = v[i] / max_value_;
            if (frac > 1.0)
                frac = 1.0;
            double y = r.top() + h * (1.0 - frac);
            if (i == 0)
                line.moveTo(x, y);
            else
                line.lineTo(x, y);
        }

        QPainterPath fill(line);
        fill.lineTo(r.right(), r.bottom());
        fill.lineTo(line.elementAt(0).x, r.bottom());
        fill.closeSubpath();
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        QColor top = t.accent;
        top.setAlpha(70);
        QColor bottom = t.accent;
        bottom.setAlpha(0);
        g.setColorAt(0, top);
        g.setColorAt(1, bottom);
        p.fillPath(fill, g);

        p.setPen(QPen(t.accent, compact_ ? 1.0 : 2.0));
        p.drawPath(line);

        // current value, top right
        p.setPen(t.text);
        QFont f = p.font();
        f.setPointSize(compact_ ? 8 : 11);
        f.setBold(!compact_);
        p.setFont(f);
        QString value =
            QString::number(history_->latest(), 'f', compact_ ? 0 : 1) + "%";
        p.drawText(r.adjusted(0, 2, -6, 0), Qt::AlignTop | Qt::AlignRight,
                   value);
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
