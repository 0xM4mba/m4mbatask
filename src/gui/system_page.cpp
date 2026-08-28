#include "gui/system_page.h"

#include "gui/sampler.h"

#include "core/meminfo.h"

#include <QDateTime>
#include <QGridLayout>
#include <QLabel>
#include <QVariant>
#include <QVBoxLayout>

namespace tmog_gui {

namespace {

QLabel* key_label(const QString& text, QWidget* parent) {
    QLabel* l = new QLabel(text, parent);
    l->setProperty("muted", true);
    return l;
}

} // namespace

SystemPage::SystemPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler) {
    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(14, 14, 14, 14);
    outer->setSpacing(10);

    QLabel* header = new QLabel(
        QString::fromStdString(sampler_->sysinfo.hostname), this);
    QFont hf = header->font();
    hf.setPointSize(15);
    hf.setBold(true);
    header->setFont(hf);
    outer->addWidget(header);

    QGridLayout* grid = new QGridLayout;
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(6);
    grid->setColumnStretch(2, 1);
    outer->addLayout(grid);

    const tmog::SystemInfo& si = sampler_->sysinfo;
    const tmog::CpuInfo& ci = sampler_->cpuinfo;
    int row = 0;

    grid->addWidget(key_label("OS", this), row, 0);
    grid->addWidget(new QLabel(QString::fromStdString(si.distro), this),
                    row++, 1);
    grid->addWidget(key_label("Kernel", this), row, 0);
    grid->addWidget(
        new QLabel(QString("linux %1 (%2)")
                       .arg(QString::fromStdString(si.kernel))
                       .arg(QString::fromStdString(si.arch)),
                   this),
        row++, 1);
    grid->addWidget(key_label("CPU", this), row, 0);
    grid->addWidget(
        new QLabel(ci.ok ? QString("%1 — %2 cores / %3 logical processors")
                               .arg(QString::fromStdString(ci.model_name))
                               .arg(ci.physical_cores)
                               .arg(ci.logical_cpus)
                         : QString("unknown"),
                   this),
        row++, 1);
    // pages are built before the sampler's first tick; read totals directly
    tmog::MemInfo mem_now = tmog::read_meminfo();
    grid->addWidget(key_label("Memory", this), row, 0);
    grid->addWidget(
        new QLabel(QString("%1 GiB").arg(
                       mem_now.total_kib / (1024.0 * 1024.0), 0, 'f', 1),
                   this),
        row++, 1);
    if (si.boot_time_epoch) {
        grid->addWidget(key_label("Booted", this), row, 0);
        grid->addWidget(
            new QLabel(QDateTime::fromSecsSinceEpoch(
                           static_cast<qint64>(si.boot_time_epoch))
                           .toString("yyyy-MM-dd hh:mm:ss"),
                       this),
            row++, 1);
    }

    grid->addWidget(key_label("Uptime", this), row, 0);
    uptime_ = new QLabel(this);
    grid->addWidget(uptime_, row++, 1);
    grid->addWidget(key_label("Load", this), row, 0);
    load_ = new QLabel(this);
    grid->addWidget(load_, row++, 1);
    grid->addWidget(key_label("Tasks", this), row, 0);
    tasks_ = new QLabel(this);
    grid->addWidget(tasks_, row++, 1);

    outer->addStretch(1);

    connect(sampler_, &Sampler::sampled, this, &SystemPage::refresh);
}

void SystemPage::refresh() {
    if (sampler_->uptime.ok) {
        long s = static_cast<long>(sampler_->uptime.uptime_s);
        uptime_->setText(QString("%1 days, %2:%3:%4")
                             .arg(s / 86400)
                             .arg((s % 86400) / 3600, 2, 10, QChar('0'))
                             .arg((s % 3600) / 60, 2, 10, QChar('0'))
                             .arg(s % 60, 2, 10, QChar('0')));
    }
    if (sampler_->load.ok)
        load_->setText(QString("%1  %2  %3")
                           .arg(sampler_->load.one, 0, 'f', 2)
                           .arg(sampler_->load.five, 0, 'f', 2)
                           .arg(sampler_->load.fifteen, 0, 'f', 2));
    if (!sampler_->rows.empty())
        tasks_->setText(QString("%1 processes").arg(sampler_->rows.size()));
}

} // namespace tmog_gui
