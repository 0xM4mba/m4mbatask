#include "gui/disk_page.h"

#include "gui/format.h"
#include "gui/graph_widget.h"
#include "gui/sampler.h"

#include <QLabel>
#include <QScrollArea>
#include <QVariant>
#include <QVBoxLayout>

namespace tmog_gui {

DiskPage::DiskPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler) {
    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    QWidget* body = new QWidget(scroll);
    list_ = new QVBoxLayout(body);
    list_->setContentsMargins(14, 14, 14, 14);
    list_->setSpacing(10);
    list_->addStretch(1);
    scroll->setWidget(body);
    outer->addWidget(scroll);

    connect(sampler_, &Sampler::sampled, this, &DiskPage::refresh);
}

void DiskPage::build_blocks() {
    for (size_t i = 0; i < sampler_->disks.size(); ++i) {
        const Sampler::DiskLive& d = sampler_->disks[i];

        QLabel* title = new QLabel(d.title, this);
        QFont tf = title->font();
        tf.setPointSize(12);
        tf.setBold(true);
        title->setFont(tf);
        list_->insertWidget(list_->count() - 1, title);

        GraphWidget* g = new GraphWidget(this);
        g->set_history(&sampler_->disks[i].read_history);
        g->set_history2(&sampler_->disks[i].write_history);
        g->set_autoscale(256.0 * 1024); // quiet disks stay readable
        g->set_unit(GraphWidget::BytesPerSec);
        g->set_show_value(false);
        g->setMinimumHeight(110);
        list_->insertWidget(list_->count() - 1, g);
        graphs_.push_back(g);

        QLabel* stats = new QLabel(this);
        stats->setProperty("muted", true);
        list_->insertWidget(list_->count() - 1, stats);
        stats_.push_back(stats);
    }
    if (sampler_->disks.empty()) {
        list_->insertWidget(0, new QLabel("No physical disks found.", this));
    }
}

void DiskPage::refresh() {
    if (graphs_.empty() && !sampler_->disks.empty())
        build_blocks();

    for (size_t i = 0; i < graphs_.size() && i < sampler_->disks.size(); ++i) {
        const Sampler::DiskLive& d = sampler_->disks[i];
        graphs_[i]->update();
        stats_[i]->setText(QString("read %1   ·   write %2   ·   busy %3%")
                               .arg(human_rate(d.read_bps))
                               .arg(human_rate(d.write_bps))
                               .arg(d.util_pct, 0, 'f', 0));
    }
}

} // namespace tmog_gui
