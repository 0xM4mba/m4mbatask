#include "gui/gpu_page.h"

#include "gui/graph_widget.h"
#include "gui/sampler.h"
#include "gui/summary_widgets.h"
#include "gui/theme.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include <vector>

namespace tmog_gui {

GpuPage::GpuPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler) {
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(12);

    // Header row with title, GPU selector dropdown, and backend badge
    QHBoxLayout* hdr = new QHBoxLayout;
    hdr->setSpacing(10);

    title_ = new QLabel("GRAPHICS CARD // GPU", this);
    QFont tf = title_->font();
    tf.setPointSize(tf.pointSize() + 3);
    tf.setBold(true);
    title_->setFont(tf);
    hdr->addWidget(title_);

    hdr->addStretch(1);

    QLabel* pick_lbl = new QLabel("Device:", this);
    pick_lbl->setProperty("muted", true);
    hdr->addWidget(pick_lbl);

    gpu_picker_ = new QComboBox(this);
    std::vector<std::string> names = sampler_->gpu_names();
    if (names.empty()) {
        gpu_picker_->addItem("No supported GPU detected");
        gpu_picker_->setEnabled(false);
    } else {
        for (size_t i = 0; i < names.size(); ++i)
            gpu_picker_->addItem(QString::fromStdString(names[i]));
        gpu_picker_->setCurrentIndex(sampler_->selected_gpu());
    }
    connect(gpu_picker_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &GpuPage::on_gpu_selected);
    hdr->addWidget(gpu_picker_);

    badge_ = new QLabel("INIT", this);
    badge_->setStyleSheet("padding: 3px 8px; border-radius: 4px;"
                          "font-weight: bold; font-size: 11px;");
    hdr->addWidget(badge_);

    root->addLayout(hdr);

    // Dual-trace utilization + VRAM graph
    load_graph_ = new GraphWidget(this);
    load_graph_->set_history(&sampler_->gpu_busy_history);
    load_graph_->set_history2(&sampler_->gpu_vram_history);
    load_graph_->set_max_value(100.0);
    load_graph_->set_unit(GraphWidget::Percent);
    load_graph_->set_label("GPU Core / VRAM %");
    load_graph_->setMinimumHeight(200);
    root->addWidget(load_graph_, 2);

    // Temperature graph
    temp_graph_ = new GraphWidget(this);
    temp_graph_->set_history(&sampler_->gpu_temp_history);
    temp_graph_->set_autoscale(100.0);
    temp_graph_->set_unit(GraphWidget::Celsius);
    temp_graph_->set_label("GPU Temperature");
    temp_graph_->setMinimumHeight(130);
    root->addWidget(temp_graph_, 1);

    // Styled anime/HUD metric cards row
    QHBoxLayout* cards = new QHBoxLayout;
    cards->setSpacing(10);

    const Theme& t = theme();

    Card* load_card = new Card("Core Load", t.accent, this);
    busy_val_ = new QLabel("—", load_card);
    QFont vf = busy_val_->font();
    vf.setPointSize(vf.pointSize() + 5);
    vf.setBold(true);
    busy_val_->setFont(vf);
    busy_bar_ = new SegmentBar(Qt::Horizontal, t.accent, load_card);
    load_card->body()->addWidget(busy_val_);
    load_card->body()->addWidget(busy_bar_);
    cards->addWidget(load_card, 1);

    Card* vram_card = new Card("VRAM", t.accent2, this);
    vram_val_ = new QLabel("—", vram_card);
    vram_val_->setFont(vf);
    vram_bar_ = new SegmentBar(Qt::Horizontal, t.accent2, vram_card);
    vram_card->body()->addWidget(vram_val_);
    vram_card->body()->addWidget(vram_bar_);
    cards->addWidget(vram_card, 1);

    Card* clk_card = new Card("Clock & Power", QColor(0x7d, 0xcf, 0xff), this);
    clock_val_ = new QLabel("— MHz", clk_card);
    clock_val_->setFont(vf);
    power_val_ = new QLabel("Power: —", clk_card);
    power_val_->setProperty("muted", true);
    clk_card->body()->addWidget(clock_val_);
    clk_card->body()->addWidget(power_val_);
    cards->addWidget(clk_card, 1);

    Card* tmp_card = new Card("Thermal", QColor(0xff, 0x7a, 0x93), this);
    temp_val_ = new QLabel("— °C", tmp_card);
    temp_val_->setFont(vf);
    QLabel* tmp_note = new QLabel("Sensor: GPU die", tmp_card);
    tmp_note->setProperty("muted", true);
    tmp_card->body()->addWidget(temp_val_);
    tmp_card->body()->addWidget(tmp_note);
    cards->addWidget(tmp_card, 1);

    root->addLayout(cards);

    detail_ = new QLabel(this);
    detail_->setProperty("muted", true);
    root->addWidget(detail_);

    connect(sampler_, &Sampler::sampled, this, &GpuPage::refresh);
    refresh();
}

void GpuPage::on_gpu_selected(int index) {
    sampler_->set_selected_gpu(index);
    refresh();
}

void GpuPage::refresh() {
    const tmog::GpuSample& g = sampler_->gpu;
    const Theme& t = theme();

    if (!g.ok) {
        badge_->setText("OFFLINE");
        badge_->setStyleSheet(
            QString("background: %1; color: %2; padding: 3px 8px;"
                    "border-radius: 4px; font-weight: bold; font-size: 11px;")
                .arg(t.grid.name())
                .arg(t.muted.name()));
        busy_val_->setText("—");
        vram_val_->setText("—");
        clock_val_->setText("— MHz");
        power_val_->setText("Power: —");
        temp_val_->setText("— °C");
        busy_bar_->set_fraction(0);
        vram_bar_->set_fraction(0);
        detail_->setText(
            "No live GPU metrics available. NVIDIA cards use libnvidia-ml.so.1 "
            "(NVML); AMD/Intel cards use Linux DRM sysfs (/sys/class/drm).");
        return;
    }

    QString src = QString::fromStdString(g.source.empty() ? "LIVE" : g.source);
    badge_->setText(src);
    badge_->setStyleSheet(
        QString("background: %1; color: %2; padding: 3px 8px;"
                "border-radius: 4px; font-weight: bold; font-size: 11px;")
            .arg(t.accent_dim.name())
            .arg(t.sel_text.name()));

    busy_val_->setText(QString("%1%").arg(g.busy_pct, 0, 'f', 1));
    busy_bar_->set_fraction(g.busy_pct / 100.0);

    if (g.vram_total_mb > 0) {
        vram_val_->setText(QString("%1%").arg(g.vram_pct, 0, 'f', 1));
        vram_bar_->set_fraction(g.vram_pct / 100.0);
    } else {
        vram_val_->setText("—");
        vram_bar_->set_fraction(0);
    }

    if (g.clock_mhz > 0)
        clock_val_->setText(QString("%1 MHz").arg(g.clock_mhz));
    else
        clock_val_->setText("— MHz");

    if (g.power_w > 0 && g.power_limit_w > 0)
        power_val_->setText(QString("Power: %1 / %2 W")
                                .arg(g.power_w, 0, 'f', 1)
                                .arg(g.power_limit_w, 0, 'f', 0));
    else if (g.power_w > 0)
        power_val_->setText(QString("Power: %1 W").arg(g.power_w, 0, 'f', 1));
    else
        power_val_->setText("Power: —");

    if (g.temp_c > 0)
        temp_val_->setText(QString("%1 °C").arg(g.temp_c, 0, 'f', 0));
    else
        temp_val_->setText("— °C");

    QString info = QString("Active: %1").arg(QString::fromStdString(g.name));
    if (g.vram_total_mb > 0) {
        info += QString("   ·   VRAM: %1 / %2 MiB")
                    .arg(g.vram_used_mb, 0, 'f', 0)
                    .arg(g.vram_total_mb, 0, 'f', 0);
    }
    if (g.mem_busy_pct > 0)
        info += QString("   ·   Memory Controller: %1%")
                    .arg(g.mem_busy_pct, 0, 'f', 0);
    detail_->setText(info);
}

} // namespace tmog_gui
