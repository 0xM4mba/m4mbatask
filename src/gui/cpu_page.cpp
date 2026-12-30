#include "gui/cpu_page.h"

#include "gui/graph_widget.h"
#include "gui/sampler.h"
#include "gui/theme.h"

#include <QGridLayout>
#include <QLabel>
#include <QVariant>
#include <QVBoxLayout>

namespace tmog_gui {

CpuPage::CpuPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    header_ = new QLabel(this);
    QFont hf = header_->font();
    hf.setPointSize(13);
    hf.setBold(true);
    header_->setFont(hf);
    layout->addWidget(header_);

    total_graph_ = new GraphWidget(this);
    total_graph_->set_label("CPU total");
    total_graph_->set_history(&sampler_->cpu_total_history);
    total_graph_->setMinimumHeight(180);
    layout->addWidget(total_graph_);

    core_grid_ = new QGridLayout;
    core_grid_->setSpacing(6);
    layout->addLayout(core_grid_);

    detail_ = new QLabel(this);
    detail_->setProperty("muted", true);
    layout->addWidget(detail_);
    layout->addStretch(1);

    const tmog::CpuInfo& ci = sampler_->cpuinfo;
    header_->setText(ci.ok
        ? QString("%1   —   %2 cores / %3 logical processors / %4 socket%5")
              .arg(QString::fromStdString(ci.model_name))
              .arg(ci.physical_cores)
              .arg(ci.logical_cpus)
              .arg(ci.sockets)
              .arg(ci.sockets == 1 ? "" : "s")
        : QString("CPU"));

    connect(sampler_, &Sampler::sampled, this, &CpuPage::refresh);
}

void CpuPage::build_core_grid() {
    const int columns = 4;
    for (size_t i = 0; i < sampler_->core_histories.size(); ++i) {
        GraphWidget* g = new GraphWidget(this);
        g->set_compact(true);
        g->set_label(QString("cpu%1").arg(i));
        g->set_history(&sampler_->core_histories[i]);
        core_grid_->addWidget(g, static_cast<int>(i) / columns,
                              static_cast<int>(i) % columns);
        core_graphs_.push_back(g);
    }
}

void CpuPage::refresh() {
    if (core_graphs_.empty() && !sampler_->core_histories.empty())
        build_core_grid();

    total_graph_->update();
    for (size_t i = 0; i < core_graphs_.size(); ++i)
        core_graphs_[i]->update();

    QString d;
    const tmog::CpuFreq& f = sampler_->cpufreq;
    if (f.ok && f.cur_khz_avg)
        d += QString("%1 GHz now").arg(f.cur_khz_avg / 1e6, 0, 'f', 2);
    if (f.ok && f.max_khz)
        d += QString("  ·  %1 GHz max").arg(f.max_khz / 1e6, 0, 'f', 2);
    if (f.ok && !f.governor.empty())
        d += QString("  ·  %1/%2")
                 .arg(QString::fromStdString(f.driver))
                 .arg(QString::fromStdString(f.governor));
    const tmog::LoadAvg& l = sampler_->load;
    if (l.ok)
        d += QString("  ·  load %1 %2 %3")
                 .arg(l.one, 0, 'f', 2)
                 .arg(l.five, 0, 'f', 2)
                 .arg(l.fifteen, 0, 'f', 2);
    detail_->setText(d);
}

} // namespace tmog_gui
