#include "gui/summary_widgets.h"

#include "gui/theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QVBoxLayout>

namespace tmog_gui {

QColor mix(const QColor& a, const QColor& b, double t) {
    return QColor(
        static_cast<int>(a.red() + (b.red() - a.red()) * t),
        static_cast<int>(a.green() + (b.green() - a.green()) * t),
        static_cast<int>(a.blue() + (b.blue() - a.blue()) * t));
}

SegmentBar::SegmentBar(Qt::Orientation orientation, const QColor& accent,
                       QWidget* parent)
    : QWidget(parent), orient_(orientation), accent_(accent), fraction_(0) {
    if (orient_ == Qt::Vertical)
        setMinimumSize(24, 60);
    else
        setMinimumSize(60, 16);
}

void SegmentBar::set_fraction(double f) {
    if (f < 0)
        f = 0;
    if (f > 1)
        f = 1;
    fraction_ = f;
    update();
}

void SegmentBar::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);

    const double pitch = 8.0, thick = 5.0; // segment + gap along the axis
    double w = width(), h = height();
    int count = static_cast<int>((orient_ == Qt::Vertical ? h : w) / pitch);
    if (count < 1)
        count = 1;
    int lit = static_cast<int>(fraction_ * count + 0.5);
    if (fraction_ > 0 && lit == 0)
        lit = 1; // any activity shows at least one segment

    // halo behind the lit block (drawn first so segments sit on top)
    if (lit > 0) {
        QRectF block;
        if (orient_ == Qt::Vertical)
            block = QRectF(0, h - lit * pitch, w, lit * pitch);
        else
            block = QRectF(0, 0, lit * pitch, h);
        QColor halo = accent_;
        halo.setAlpha(30);
        p.setBrush(halo);
        p.drawRoundedRect(block.adjusted(-4, -4, 4, 4), 6, 6);
        halo.setAlpha(45);
        p.setBrush(halo);
        p.drawRoundedRect(block.adjusted(-1.5, -1.5, 1.5, 1.5), 4, 4);
    }

    QColor dim = accent_;
    dim.setAlpha(52);
    for (int i = 0; i < count; ++i) {
        QRectF seg;
        if (orient_ == Qt::Vertical)
            seg = QRectF(1, h - (i + 1) * pitch + (pitch - thick), w - 2,
                         thick);
        else
            seg = QRectF(i * pitch, 1, thick, h - 2);
        p.setBrush(i < lit ? accent_ : dim);
        p.drawRoundedRect(seg, 1.5, 1.5);
    }
}

Card::Card(const QString& title, const QColor& accent, QWidget* parent)
    : QWidget(parent), accent_(accent) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 8, 12, 10);
    layout->setSpacing(6);

    value_ = new QLabel(this);
    value_->setStyleSheet(QString("color: %1; font-weight: bold;"
                                  " font-size: 13px;")
                              .arg(accent_.name()));
    if (title.isEmpty()) {
        value_->hide(); // gauge cluster: no header row at all
    } else {
        QHBoxLayout* header = new QHBoxLayout;
        QLabel* t = new QLabel(title, this);
        QFont f = t->font();
        f.setBold(true);
        t->setFont(f);
        header->addWidget(t);
        header->addStretch(1);
        header->addWidget(value_);
        layout->addLayout(header);
    }

    body_ = new QVBoxLayout;
    body_->setSpacing(6);
    layout->addLayout(body_, 1);
}

void Card::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Theme& t = theme();
    QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QColor border = accent_;
    border.setAlpha(105);
    p.setPen(border);
    p.setBrush(mix(t.base, accent_, 0.06));
    p.drawRoundedRect(r, 8, 8);

    // Subtle anime/HUD corner tick accents (top-left and bottom-right)
    QColor corner = accent_;
    corner.setAlpha(200);
    p.setPen(QPen(corner, 1.6));
    const double len = 10.0;
    p.drawLine(QPointF(r.left() + 6, r.top() + 1.0),
               QPointF(r.left() + 6 + len, r.top() + 1.0));
    p.drawLine(QPointF(r.left() + 1.0, r.top() + 6),
               QPointF(r.left() + 1.0, r.top() + 6 + len));
    p.drawLine(QPointF(r.right() - 6, r.bottom() - 1.0),
               QPointF(r.right() - 6 - len, r.bottom() - 1.0));
    p.drawLine(QPointF(r.right() - 1.0, r.bottom() - 6),
               QPointF(r.right() - 1.0, r.bottom() - 6 - len));
}

} // namespace tmog_gui
