#include "gui/memory_page.h"

#include "gui/graph_widget.h"
#include "gui/sampler.h"
#include "gui/theme.h"

#include "core/meminfo.h"

#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QStringList>
#include <QVBoxLayout>

namespace tmog_gui {

namespace {

QString gib(unsigned long long kib) {
    return QString("%1 GiB").arg(kib / (1024.0 * 1024.0), 0, 'f', 1);
}

// ARC segment matches the graphs' secondary trace amber.
const QColor kArcColor(0xd0, 0xa0, 0x35);

QString swatch(const QColor& c, const QString& label) {
    return QString::fromUtf8("<span style=\"color:%1\">■</span> %2")
        .arg(c.name())
        .arg(label);
}

} // namespace

// One-row stacked bar of the physical-RAM composition. Pure paint, no
// signals, so it needs no moc entry.
class MemBar : public QWidget {
public:
    explicit MemBar(QWidget* parent = 0) : QWidget(parent) {
        setFixedHeight(34);
    }

    void set(const tmog::MemComposition& c) {
        comp_ = c;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) {
        QPainter p(this);
        const Theme& t = theme();
        p.fillRect(rect(), t.base);

        // denominator = sum of the parts, so a skewed snapshot can never
        // paint past the right edge
        double sum = static_cast<double>(comp_.used_kib + comp_.arc_kib +
                                         comp_.cached_kib + comp_.buffers_kib +
                                         comp_.free_kib);
        if (comp_.ok && sum > 0) {
            const struct {
                unsigned long long kib;
                QColor color;
            } segs[] = {{comp_.used_kib, t.accent},
                        {comp_.arc_kib, kArcColor},
                        {comp_.cached_kib, t.accent_dim},
                        {comp_.buffers_kib, t.muted},
                        {comp_.free_kib, t.grid}};
            double w = width() - 2.0;
            double x = 1.0, cum = 0.0;
            for (size_t i = 0; i < sizeof segs / sizeof segs[0]; ++i) {
                cum += static_cast<double>(segs[i].kib);
                double x_end = 1.0 + w * (cum / sum);
                p.fillRect(QRectF(x, 1.0, x_end - x, height() - 2.0),
                           segs[i].color);
                x = x_end;
            }
        }

        p.setPen(t.border);
        p.drawRect(QRectF(0.5, 0.5, width() - 1.0, height() - 1.0));
    }

private:
    tmog::MemComposition comp_;
};

MemoryPage::MemoryPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    header_ = new QLabel("Memory", this);
    QFont hf = header_->font();
    hf.setPointSize(13);
    hf.setBold(true);
    header_->setFont(hf);
    layout->addWidget(header_);

    graph_ = new GraphWidget(this);
    graph_->set_label("In use %");
    graph_->set_history(&sampler_->mem_history);
    graph_->setMinimumHeight(180);
    layout->addWidget(graph_);

    bar_ = new MemBar(this);
    layout->addWidget(bar_);

    legend_ = new QLabel(this);
    legend_->setStyleSheet("color: #7f9a7f;");
    legend_->setWordWrap(true);
    layout->addWidget(legend_);

    detail_ = new QLabel(this);
    detail_->setStyleSheet("color: #7f9a7f;");
    detail_->setWordWrap(true);
    layout->addWidget(detail_);

    psi_ = new QLabel(this);
    psi_->setStyleSheet("color: #7f9a7f;");
    psi_->setToolTip("Pressure Stall Information: share of the recent "
                     "10s / 60s / 5min that at least one task (some) or "
                     "every task (full) sat stalled waiting on memory");
    layout->addWidget(psi_);
    layout->addStretch(1);

    connect(sampler_, &Sampler::sampled, this, &MemoryPage::refresh);
}

void MemoryPage::refresh() {
    graph_->update();
    const tmog::MemInfo& m = sampler_->mem;
    if (!m.ok)
        return;
    header_->setText(QString("Memory   —   %1 of %2 in use")
                         .arg(gib(tmog::mem_used_kib(m)))
                         .arg(gib(m.total_kib)));

    const tmog::MemComposition& c = sampler_->mem_comp;
    bar_->set(c);
    if (c.ok) {
        const Theme& t = theme();
        QStringList parts;
        parts << swatch(t.accent, "in use " + gib(c.used_kib));
        if (c.arc_kib)
            parts << swatch(kArcColor, "zfs arc " + gib(c.arc_kib));
        parts << swatch(t.accent_dim, "cached " + gib(c.cached_kib))
              << swatch(t.muted, "buffers " + gib(c.buffers_kib))
              << swatch(t.grid, "free " + gib(c.free_kib));
        legend_->setText(parts.join("&nbsp;&nbsp;&nbsp;&nbsp;"));
    }

    QString d = QString("available %1  ·  cached %2  ·  buffers %3")
                    .arg(gib(m.available_kib))
                    .arg(gib(m.cached_kib))
                    .arg(gib(m.buffers_kib));
    if (sampler_->arc.ok)
        d += QString("  ·  zfs arc %1 (counted as cache)")
                 .arg(gib(sampler_->arc.size_bytes / 1024));
    if (m.swap_total_kib)
        d += QString("  ·  swap %1 of %2")
                 .arg(gib(m.swap_total_kib - m.swap_free_kib))
                 .arg(gib(m.swap_total_kib));
    else
        d += "  ·  no swap";
    detail_->setText(d);

    const tmog::Pressure& ps = sampler_->psi_mem;
    if (ps.ok) {
        QString s = QString("pressure   ·   some %1% / %2% / %3%")
                        .arg(ps.some.avg10, 0, 'f', 2)
                        .arg(ps.some.avg60, 0, 'f', 2)
                        .arg(ps.some.avg300, 0, 'f', 2);
        if (ps.full.ok)
            s += QString("   ·   full %1% / %2% / %3%")
                     .arg(ps.full.avg10, 0, 'f', 2)
                     .arg(ps.full.avg60, 0, 'f', 2)
                     .arg(ps.full.avg300, 0, 'f', 2);
        s += "   (10s / 60s / 5m stalled)";
        psi_->setText(s);
    } else {
        psi_->setText("pressure: PSI not available on this kernel");
    }
}

} // namespace tmog_gui
