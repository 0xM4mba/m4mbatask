#include "gui/thermals_page.h"

#include "gui/graph_widget.h"
#include "gui/sampler.h"

#include <QGridLayout>
#include <QLabel>
#include <QScrollArea>
#include <QVariant>
#include <QVBoxLayout>

namespace tmog_gui {

namespace {

QString value_text(const tmog::HwmonReading& r) {
    switch (r.kind) {
    case 't':
        return QString("%1 °C").arg(r.value, 0, 'f', 1);
    case 'f':
        return QString("%1 rpm").arg(r.value, 0, 'f', 0);
    case 'v':
        return QString("%1 V").arg(r.value, 0, 'f', 2);
    }
    return QString::number(r.value);
}

} // namespace

ThermalsPage::ThermalsPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler), graph_(0) {
    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(14, 14, 14, 14);
    outer->setSpacing(10);

    QLabel* header = new QLabel("Thermals & sensors", this);
    QFont hf = header->font();
    hf.setPointSize(13);
    hf.setBold(true);
    header->setFont(hf);
    outer->addWidget(header);

    graph_ = new GraphWidget(this);
    // CPU package, not the hottest sensor -- the NVMe drives run far
    // hotter than the CPU and drowned out the trend. Caption is replaced
    // with the real sensor name on the first sample.
    graph_->set_label("cpu temperature");
    graph_->set_history(&sampler_->cpu_temp_history);
    graph_->set_autoscale(80.0); // °C; scale grows past 80 if needed
    graph_->set_unit(GraphWidget::Celsius);
    graph_->setMinimumHeight(140);
    outer->addWidget(graph_);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    QWidget* body = new QWidget(scroll);
    grid_ = new QGridLayout(body);
    grid_->setContentsMargins(0, 4, 0, 4);
    grid_->setHorizontalSpacing(24);
    grid_->setVerticalSpacing(4);
    grid_->setColumnStretch(3, 1);
    scroll->setWidget(body);
    outer->addWidget(scroll, 1);

    connect(sampler_, &Sampler::sampled, this, &ThermalsPage::refresh);
}

void ThermalsPage::build_rows() {
    const std::vector<tmog::HwmonReading>& s = sampler_->sensors;
    const tmog::CpuTemp& cpu = sampler_->cpu_temp;
    graph_->set_label(cpu.ok ? QString::fromUtf8("%1 · %2")
                                   .arg(QString::fromStdString(cpu.chip))
                                   .arg(QString::fromStdString(cpu.label))
                             : QString("hottest sensor (no cpu sensor)"));
    std::string last_chip;
    for (size_t i = 0; i < s.size(); ++i) {
        QLabel* chip = new QLabel(
            s[i].chip == last_chip ? "" : QString::fromStdString(s[i].chip),
            this);
        chip->setProperty("muted", true);
        last_chip = s[i].chip;
        QLabel* label = new QLabel(QString::fromStdString(s[i].label), this);
        QLabel* value = new QLabel(this);
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        // mark the one sensor the graph above is tracking
        if (cpu.ok && s[i].chip == cpu.chip && s[i].sensor == cpu.sensor) {
            QFont bold = label->font();
            bold.setBold(true);
            label->setFont(bold);
            value->setFont(bold);
        }
        int row = static_cast<int>(i);
        grid_->addWidget(chip, row, 0);
        grid_->addWidget(label, row, 1);
        grid_->addWidget(value, row, 2);
        values_.push_back(value);
    }
    if (s.empty())
        grid_->addWidget(new QLabel("No hwmon sensors on this box.", this),
                         0, 0);
}

void ThermalsPage::refresh() {
    if (values_.empty() && !sampler_->sensors.empty())
        build_rows();

    graph_->update();
    // sensor list order is stable (sorted dirs); values refresh in place
    for (size_t i = 0; i < values_.size() && i < sampler_->sensors.size(); ++i)
        values_[i]->setText(value_text(sampler_->sensors[i]));
}

} // namespace tmog_gui
