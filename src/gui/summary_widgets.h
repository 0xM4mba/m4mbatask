#ifndef EVILDOJO_TMOG_GUI_SUMMARY_WIDGETS_H
#define EVILDOJO_TMOG_GUI_SUMMARY_WIDGETS_H

#include <QColor>
#include <QWidget>

class QLabel;
class QVBoxLayout;

namespace tmog_gui {

// Blend helper shared by the summary look: t=0 -> a, t=1 -> b.
QColor mix(const QColor& a, const QColor& b, double t);

// LED-segment meter in the TMOG style: dim unlit segments in the accent
// hue, a glowing lit block filling from the bottom (vertical) or the
// left (horizontal). Pure paint, no moc entry needed.
class SegmentBar : public QWidget {
public:
    SegmentBar(Qt::Orientation orientation, const QColor& accent,
               QWidget* parent = 0);

    void set_fraction(double f); // clamped to [0,1]

protected:
    void paintEvent(QPaintEvent*);

private:
    Qt::Orientation orient_;
    QColor accent_;
    double fraction_;
};

// Rounded summary panel: accent-tinted wash + border, a header with the
// title left and a live value right, and a body layout for content.
// Per-panel accents are fixed (TMOG's signature), independent of theme.
class Card : public QWidget {
public:
    Card(const QString& title, const QColor& accent, QWidget* parent = 0);

    QLabel* value_label() { return value_; }
    QVBoxLayout* body() { return body_; }
    const QColor& accent() const { return accent_; }

protected:
    void paintEvent(QPaintEvent*);

private:
    QColor accent_;
    QLabel* value_;
    QVBoxLayout* body_;
};

} // namespace tmog_gui

#endif
