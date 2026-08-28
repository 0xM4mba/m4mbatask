#include "gui/memory_page.h"

#include "gui/graph_widget.h"
#include "gui/sampler.h"

#include <QLabel>
#include <QVBoxLayout>

namespace tmog_gui {

namespace {

QString gib(unsigned long long kib) {
    return QString("%1 GiB").arg(kib / (1024.0 * 1024.0), 0, 'f', 1);
}

} // namespace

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

    detail_ = new QLabel(this);
    detail_->setStyleSheet("color: #7f9a7f;");
    detail_->setWordWrap(true);
    layout->addWidget(detail_);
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
}

} // namespace tmog_gui
