#include "gui/net_page.h"

#include "gui/format.h"
#include "gui/graph_widget.h"
#include "gui/sampler.h"

#include <QLabel>
#include <QScrollArea>
#include <QVariant>
#include <QVBoxLayout>

namespace tmog_gui {

NetPage::NetPage(Sampler* sampler, QWidget* parent)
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

    connect(sampler_, &Sampler::sampled, this, &NetPage::refresh);
}

void NetPage::build_blocks() {
    for (size_t i = 0; i < sampler_->nets.size(); ++i) {
        QLabel* title = new QLabel(this);
        QFont tf = title->font();
        tf.setPointSize(12);
        tf.setBold(true);
        title->setFont(tf);
        list_->insertWidget(list_->count() - 1, title);
        titles_.push_back(title);

        GraphWidget* g = new GraphWidget(this);
        g->set_history(&sampler_->nets[i].rx_history);
        g->set_history2(&sampler_->nets[i].tx_history);
        g->set_autoscale(128.0 * 1024);
        g->set_unit(GraphWidget::BytesPerSec);
        g->set_show_value(false);
        g->setMinimumHeight(100);
        list_->insertWidget(list_->count() - 1, g);
        graphs_.push_back(g);

        QLabel* stats = new QLabel(this);
        stats->setProperty("muted", true);
        list_->insertWidget(list_->count() - 1, stats);
        stats_.push_back(stats);
    }
    if (sampler_->nets.empty())
        list_->insertWidget(0, new QLabel("No network interfaces.", this));
}

void NetPage::refresh() {
    if (graphs_.empty() && !sampler_->nets.empty())
        build_blocks();

    for (size_t i = 0; i < graphs_.size() && i < sampler_->nets.size(); ++i) {
        const Sampler::NetLive& n = sampler_->nets[i];
        QString head = QString::fromStdString(n.name);
        if (!n.link.kind.empty())
            head += QString("   ·   %1").arg(QString::fromStdString(n.link.kind));
        if (!n.link.operstate.empty())
            head += QString("   ·   %1").arg(
                QString::fromStdString(n.link.operstate));
        if (n.link.speed_mbps > 0)
            head += QString("   ·   %1 Mb/s").arg(n.link.speed_mbps);
        titles_[i]->setText(head);

        graphs_[i]->update();
        QString s = QString("rx %1 (total %2)   ·   tx %3 (total %4)")
                        .arg(human_rate(n.rx_bps))
                        .arg(human_total(n.rx_total))
                        .arg(human_rate(n.tx_bps))
                        .arg(human_total(n.tx_total));
        if (!n.link.address.empty())
            s += QString("   ·   %1").arg(QString::fromStdString(n.link.address));
        stats_[i]->setText(s);
    }
}

} // namespace tmog_gui
