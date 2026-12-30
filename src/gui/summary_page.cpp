#include "gui/summary_page.h"

#include "gui/format.h"
#include "gui/graph_widget.h"
#include "gui/sampler.h"
#include "gui/summary_widgets.h"
#include "gui/theme.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLinearGradient>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QVariant>

namespace tmog_gui {

namespace {

// TMOG's per-panel accents — deliberately fixed, independent of theme.
const QColor kGreen(0x35, 0xd0, 0x7f);   // cpu, disks
const QColor kRed(0xe0, 0x55, 0x55);     // clock, kernel trace
const QColor kYellow(0xe6, 0xc5, 0x45);  // temp gauge, energy
const QColor kBlue(0x4d, 0x9d, 0xe0);    // gpu, network
const QColor kMagenta(0xc9, 0x5f, 0xd6); // memory
const QColor kOrange(0xe0, 0x88, 0x40);  // thermals, temp trace
const double kTempScale = 110.0;         // right-axis + thermal strips

QString gib1(unsigned long long kib) {
    return QString("%1 GiB").arg(kib / (1024.0 * 1024.0), 0, 'f', 1);
}

QString mib_or_gib(unsigned long long bytes) {
    if (bytes >= 1024ULL * 1024 * 1024)
        return QString("%1 GiB").arg(bytes / (1024.0 * 1024 * 1024), 0, 'f',
                                     1);
    return QString("%1 MiB").arg(bytes / (1024.0 * 1024), 0, 'f', 1);
}

QPainterPath history_path(const tmog::History& h, const QRectF& r,
                          double max_val) {
    QPainterPath path;
    std::vector<double> v = h.to_vector();
    size_t cap = h.capacity(), n = v.size();
    if (n == 0 || max_val <= 0)
        return path;
    double denom = cap > 1 ? static_cast<double>(cap - 1) : 1.0;
    for (size_t i = 0; i < n; ++i) {
        double x = r.left() + r.width() * (cap - 1 - (n - 1 - i)) / denom;
        double frac = v[i] / max_val;
        if (frac > 1.0)
            frac = 1.0;
        if (frac < 0.0)
            frac = 0.0;
        double y = r.top() + r.height() * (1.0 - frac);
        if (i == 0)
            path.moveTo(x, y);
        else
            path.lineTo(x, y);
    }
    return path;
}

void draw_glow_path(QPainter& p, const QPainterPath& path,
                    const QColor& color, double w) {
    if (path.isEmpty())
        return;
    QColor halo = color;
    halo.setAlpha(26);
    p.setPen(QPen(halo, w * 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path);
    halo.setAlpha(60);
    p.setPen(QPen(halo, w * 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path);
    p.setPen(QPen(color, w));
    p.drawPath(path);
}

void fill_under(QPainter& p, const QPainterPath& line, const QRectF& r,
                const QColor& color) {
    if (line.isEmpty())
        return;
    QPainterPath area(line);
    area.lineTo(r.right(), r.bottom());
    area.lineTo(line.elementAt(0).x, r.bottom());
    area.closeSubpath();
    QLinearGradient g(r.topLeft(), r.bottomLeft());
    QColor top = color, bottom = color;
    top.setAlpha(60);
    bottom.setAlpha(0);
    g.setColorAt(0, top);
    g.setColorAt(1, bottom);
    p.fillPath(area, g);
}

QTableWidgetItem* cell(const QString& text, bool numeric) {
    QTableWidgetItem* item = new QTableWidgetItem(text);
    item->setFlags(Qt::ItemIsEnabled);
    if (numeric)
        item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return item;
}

QString swatch_legend(const QColor& c, const QString& label) {
    return QString::fromUtf8("<span style=\"color:%1\">●</span> %2")
        .arg(c.name())
        .arg(label);
}

} // namespace

// Utilization (green, filled) + kernel (red, filled) on a 0-100% left
// axis, hottest temperature (orange) on a 0-110 deg right axis.
class OverviewGraph : public QWidget {
public:
    OverviewGraph(const tmog::History* util, const tmog::History* kern,
                  const tmog::History* temp, QWidget* parent = 0)
        : QWidget(parent), util_(util), kern_(kern), temp_(temp) {
        setMinimumHeight(140);
    }

protected:
    void paintEvent(QPaintEvent*) {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const Theme& t = theme();

        const double gutter = 34.0;
        QRectF r = QRectF(rect()).adjusted(gutter, 3, -gutter, -12);
        p.fillRect(r, t.base);
        p.setPen(t.grid);
        for (int i = 1; i <= 3; ++i) {
            qreal y = r.top() + r.height() * i / 4.0;
            p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
        }

        QPainterPath kern = history_path(*kern_, r, 100.0);
        fill_under(p, kern, r, kRed);
        QPainterPath util = history_path(*util_, r, 100.0);
        fill_under(p, util, r, kGreen);
        draw_glow_path(p, kern, kRed, 1.6);
        draw_glow_path(p, util, kGreen, 2.0);
        draw_glow_path(p, history_path(*temp_, r, kTempScale), kOrange, 1.6);

        QFont f = p.font();
        f.setPointSizeF(7.5);
        p.setFont(f);
        const char* left[] = {"100%", "50%", "0%"};
        const char* right[] = {"110\xc2\xb0", "55\xc2\xb0", "0\xc2\xb0"};
        for (int i = 0; i < 3; ++i) {
            qreal y = r.top() + r.height() * i / 2.0;
            QRectF lr(0, y - 7, gutter - 5, 14);
            p.setPen(t.muted);
            p.drawText(lr, Qt::AlignRight | Qt::AlignVCenter,
                       QString::fromUtf8(left[i]));
            QRectF rr(r.right() + 5, y - 7, gutter - 5, 14);
            p.setPen(kOrange);
            p.drawText(rr, Qt::AlignLeft | Qt::AlignVCenter,
                       QString::fromUtf8(right[i]));
        }

        p.setPen(t.border);
        p.setBrush(Qt::NoBrush);
        p.drawRect(r);
    }

private:
    const tmog::History *util_, *kern_, *temp_;
};

namespace {

// One column of the gauge cluster: name on top, bar, value below.
QWidget* gauge_column(const char* name, const QColor& accent,
                      SegmentBar*& bar_out, QLabel*& value_out,
                      QWidget* parent) {
    QWidget* col = new QWidget(parent);
    QVBoxLayout* v = new QVBoxLayout(col);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(4);
    QLabel* title = new QLabel(name, col);
    title->setAlignment(Qt::AlignHCenter);
    title->setStyleSheet(QString("color: %1; font-weight: bold;"
                                 " font-size: 10px;")
                             .arg(accent.name()));
    v->addWidget(title);
    bar_out = new SegmentBar(Qt::Vertical, accent, col);
    v->addWidget(bar_out, 1);
    value_out = new QLabel(QString::fromUtf8("—"), col);
    value_out->setAlignment(Qt::AlignHCenter);
    value_out->setStyleSheet("font-size: 10px;");
    v->addWidget(value_out);
    return col;
}

// Mini panel: one detail line + a horizontal LED strip.
Card* mini_card(const QString& title, const QColor& accent,
                QLabel*& line_out, SegmentBar*& strip_out, QWidget* parent) {
    Card* c = new Card(title, accent, parent);
    line_out = new QLabel(c);
    line_out->setProperty("muted", true);
    line_out->setStyleSheet("font-size: 10px;");
    c->body()->addWidget(line_out);
    strip_out = new SegmentBar(Qt::Horizontal, accent, c);
    c->body()->addWidget(strip_out);
    return c;
}

} // namespace

SummaryPage::SummaryPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler), net_peak_bps_(1024.0 * 1024) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    // ── row 1: gauges · CPU overview · top processes ──────────────────
    QHBoxLayout* row1 = new QHBoxLayout;
    row1->setSpacing(10);

    Card* gauges = new Card("", kGreen, this);
    QHBoxLayout* gl = new QHBoxLayout;
    gl->setSpacing(8);
    gl->addWidget(gauge_column("CPU", kGreen, g_cpu_, v_cpu_, gauges));
    gl->addWidget(gauge_column("Clock", kRed, g_clock_, v_clock_, gauges));
    gl->addWidget(gauge_column("Temp", kYellow, g_temp_, v_temp_, gauges));
    gl->addWidget(gauge_column("GPU", kBlue, g_gpu_, v_gpu_, gauges));
    gauges->body()->addLayout(gl, 1);
    gauges->setFixedWidth(196);
    row1->addWidget(gauges);

    overview_card_ = new Card("CPU Overview", kGreen, this);
    QLabel* legend = new QLabel(this);
    legend->setStyleSheet("font-size: 10px;");
    legend->setText(swatch_legend(kGreen, "Utilization") +
                    "&nbsp;&nbsp;&nbsp;" + swatch_legend(kRed, "Kernel") +
                    "&nbsp;&nbsp;&nbsp;" +
                    swatch_legend(kOrange, "Temperature"));
    overview_card_->body()->addWidget(legend);
    overview_ = new OverviewGraph(&sampler_->cpu_total_history,
                                  &sampler_->kernel_history,
                                  &sampler_->cpu_temp_history, this);
    overview_card_->body()->addWidget(overview_, 1);
    QHBoxLayout* ofoot = new QHBoxLayout;
    QLabel* oleft = new QLabel(
        QString("%1 logical processors").arg(sampler_->cpuinfo.logical_cpus),
        this);
    oleft->setProperty("muted", true);
    oleft->setStyleSheet("font-size: 10px;");
    ofoot->addWidget(oleft);
    ofoot->addStretch(1);
    overview_right_ = new QLabel(this);
    overview_right_->setProperty("muted", true);
    overview_right_->setStyleSheet("font-size: 10px;");
    ofoot->addWidget(overview_right_);
    overview_card_->body()->addLayout(ofoot);
    row1->addWidget(overview_card_, 5);

    procs_card_ = new Card("Top CPU processes", kGreen, this);
    procs_ = new QTableWidget(this);
    procs_->setColumnCount(4);
    QStringList headers;
    headers << "PID" << "Name" << "CPU %" << "Memory";
    procs_->setHorizontalHeaderLabels(headers);
    procs_->verticalHeader()->setVisible(false);
    procs_->verticalHeader()->setDefaultSectionSize(19);
    procs_->setShowGrid(false);
    procs_->setSelectionMode(QAbstractItemView::NoSelection);
    procs_->setFocusPolicy(Qt::NoFocus);
    procs_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    procs_->horizontalHeader()->setSectionsClickable(false);
    procs_->horizontalHeader()->setSectionResizeMode(1,
                                                     QHeaderView::Stretch);
    procs_->setColumnWidth(0, 52);
    procs_->setColumnWidth(2, 52);
    procs_->setColumnWidth(3, 68);
    procs_->setStyleSheet("font-size: 10px;");
    procs_card_->body()->addWidget(procs_, 1);
    row1->addWidget(procs_card_, 4);

    layout->addLayout(row1, 5);

    // ── row 2: memory utilization ─────────────────────────────────────
    mem_card_ = new Card("Memory Utilization", kMagenta, this);
    QHBoxLayout* mrow = new QHBoxLayout;
    mrow->setSpacing(10);
    QVBoxLayout* mbar = new QVBoxLayout;
    mem_bar_ = new SegmentBar(Qt::Vertical, kMagenta, this);
    mem_bar_->setFixedWidth(34);
    mbar->addWidget(mem_bar_, 1);
    mem_bar_val_ = new QLabel(this);
    mem_bar_val_->setAlignment(Qt::AlignHCenter);
    mem_bar_val_->setStyleSheet("font-size: 10px;");
    mbar->addWidget(mem_bar_val_);
    mrow->addLayout(mbar);
    mem_graph_ = new GraphWidget(this);
    mem_graph_->set_history(&sampler_->mem_history);
    mem_graph_->set_accent(kMagenta);
    mem_graph_->set_show_value(false);
    mem_graph_->setMinimumHeight(80);
    mrow->addWidget(mem_graph_, 1);
    mem_card_->body()->addLayout(mrow, 1);
    QHBoxLayout* mfoot = new QHBoxLayout;
    mem_avail_ = new QLabel(this);
    mem_cached_ = new QLabel(this);
    mem_swap_ = new QLabel(this);
    QLabel* mlabels[] = {mem_avail_, mem_cached_, mem_swap_};
    for (int i = 0; i < 3; ++i) {
        mlabels[i]->setProperty("muted", true);
        mlabels[i]->setStyleSheet("font-size: 10px;");
        mfoot->addWidget(mlabels[i]);
        if (i < 2)
            mfoot->addStretch(1);
    }
    mem_card_->body()->addLayout(mfoot);
    layout->addWidget(mem_card_, 3);

    // ── rows 3+4: mini panels ─────────────────────────────────────────
    QHBoxLayout* row3 = new QHBoxLayout;
    row3->setSpacing(10);
    disk_card_ = mini_card("Disks", kGreen, disk_line_, disk_strip_, this);
    net_card_ = mini_card("Network", kBlue, net_line_, net_strip_, this);
    energy_card_ =
        mini_card("Energy", kYellow, energy_line_, energy_strip_, this);
    row3->addWidget(disk_card_, 1);
    row3->addWidget(net_card_, 1);
    row3->addWidget(energy_card_, 1);
    layout->addLayout(row3);

    QHBoxLayout* row4 = new QHBoxLayout;
    row4->setSpacing(10);
    gpu_card_ = mini_card("GPU 0", kBlue, gpu_line_, gpu_strip_, this);
    thermal_card_ =
        mini_card("Thermals", kOrange, thermal_line_, thermal_strip_, this);
    row4->addWidget(gpu_card_, 1);
    row4->addWidget(thermal_card_, 1);
    layout->addLayout(row4);

    connect(sampler_, &Sampler::sampled, this, &SummaryPage::refresh);
}

void SummaryPage::refresh() {
    Sampler* s = sampler_;
    // headline temperature = CPU package (what btop calls CPU temp);
    // hottest-of-everything only stands in when no CPU sensor exists
    const double cpu_c = s->cpu_temp.ok ? s->cpu_temp.value_c : s->hottest_c;

    // gauges
    g_cpu_->set_fraction(s->cpu_total_pct / 100.0);
    v_cpu_->setText(QString("%1%").arg(s->cpu_total_pct, 0, 'f', 1));
    if (s->cpufreq.ok && s->cpufreq.max_khz > 0) {
        g_clock_->set_fraction(static_cast<double>(s->cpufreq.cur_khz_avg) /
                               static_cast<double>(s->cpufreq.max_khz));
        v_clock_->setText(
            QString("%1 GHz").arg(s->cpufreq.cur_khz_avg / 1e6, 0, 'f', 2));
    }
    g_temp_->set_fraction(cpu_c / kTempScale);
    v_temp_->setText(QString::fromUtf8("%1 °C").arg(cpu_c, 0, 'f', 1));
    if (s->gpu.ok) {
        g_gpu_->set_fraction(s->gpu.busy_pct / 100.0);
        v_gpu_->setText(QString("%1%").arg(s->gpu.busy_pct, 0, 'f', 0));
    }

    // cpu overview
    overview_->update();
    overview_card_->value_label()->setText(
        QString("%1%").arg(s->cpu_total_pct, 0, 'f', 1));
    if (s->cpufreq.ok)
        overview_right_->setText(QString("%1 / %2")
                                     .arg(s->cpufreq.driver.c_str())
                                     .arg(s->cpufreq.governor.c_str()));

    // top processes
    std::vector<tmog::ProcessRow> rows = s->rows;
    tmog::sort_rows(rows, tmog::SORT_CPU, true);
    procs_card_->value_label()->setText(
        QString("%1 total").arg(rows.size()));
    int n = static_cast<int>(rows.size() < 12 ? rows.size() : 12);
    procs_->setUpdatesEnabled(false);
    procs_->setRowCount(n);
    for (int i = 0; i < n; ++i) {
        const tmog::ProcessRow& r = rows[i];
        procs_->setItem(i, 0, cell(QString::number(r.pid), true));
        QTableWidgetItem* name = cell(QString::fromStdString(r.name), false);
        name->setToolTip(QString::fromStdString(r.cmdline));
        procs_->setItem(i, 1, name);
        QTableWidgetItem* cpu =
            cell(QString("%1%").arg(r.cpu_pct, 0, 'f', 1), true);
        cpu->setForeground(kGreen);
        procs_->setItem(i, 2, cpu);
        procs_->setItem(i, 3, cell(mib_or_gib(r.rss_bytes), true));
    }
    procs_->setUpdatesEnabled(true);

    // memory
    const tmog::MemInfo& m = s->mem;
    if (m.ok) {
        double used_pct = tmog::mem_used_pct(m);
        mem_bar_->set_fraction(used_pct / 100.0);
        mem_bar_val_->setText(QString("%1%").arg(used_pct, 0, 'f', 1));
        mem_card_->value_label()->setText(
            QString("%1 / %2")
                .arg(gib1(tmog::mem_used_kib(m)))
                .arg(gib1(m.total_kib)));
        mem_avail_->setText("Available " + gib1(m.available_kib));
        mem_cached_->setText("Cached " + gib1(m.cached_kib));
        mem_swap_->setText(
            m.swap_total_kib
                ? "Swap " + gib1(m.swap_total_kib - m.swap_free_kib)
                : QString("Swap none"));
        mem_graph_->update();
    }

    // disks
    double rd = 0, wr = 0, util = 0;
    for (size_t i = 0; i < s->disks.size(); ++i) {
        rd += s->disks[i].read_bps;
        wr += s->disks[i].write_bps;
        if (s->disks[i].util_pct > util)
            util = s->disks[i].util_pct;
    }
    disk_card_->value_label()->setText(QString("%1%").arg(util, 0, 'f', 1));
    disk_line_->setText(
        QString("R: %1   W: %2").arg(human_rate(rd)).arg(human_rate(wr)));
    disk_strip_->set_fraction(util / 100.0);

    // network
    double rx = 0, tx = 0;
    for (size_t i = 0; i < s->nets.size(); ++i) {
        rx += s->nets[i].rx_bps;
        tx += s->nets[i].tx_bps;
    }
    double total = rx + tx;
    if (total > net_peak_bps_)
        net_peak_bps_ = total;
    net_card_->value_label()->setText(human_rate(total));
    net_line_->setText(
        QString("R: %1   S: %2").arg(human_rate(rx)).arg(human_rate(tx)));
    net_strip_->set_fraction(total / net_peak_bps_);

    // energy — GPU draw via NVML; RAPL is root-only on this box
    if (s->gpu.ok && s->gpu.power_w > 0) {
        energy_card_->value_label()->setText(
            QString("%1 W").arg(s->gpu.power_w, 0, 'f', 0));
        energy_line_->setText(
            s->gpu.power_limit_w > 0
                ? QString("GPU draw · limit %1 W")
                      .arg(s->gpu.power_limit_w, 0, 'f', 0)
                : QString("GPU power draw"));
        double lim = s->gpu.power_limit_w > 0 ? s->gpu.power_limit_w : 250.0;
        energy_strip_->set_fraction(s->gpu.power_w / lim);
    } else {
        energy_card_->value_label()->setText(QString::fromUtf8("—"));
        energy_line_->setText("no readable power source (RAPL needs root)");
        energy_strip_->set_fraction(0);
    }

    // gpu
    if (s->gpu.ok) {
        gpu_card_->value_label()->setText(
            QString("%1%").arg(s->gpu.busy_pct, 0, 'f', 1));
        gpu_line_->setText(QString::fromUtf8("%1 · %2 MHz · vram %3%")
                               .arg(s->gpu.name.c_str())
                               .arg(s->gpu.clock_mhz)
                               .arg(s->gpu.vram_pct, 0, 'f', 0));
        gpu_strip_->set_fraction(s->gpu.busy_pct / 100.0);
    } else {
        gpu_card_->value_label()->setText(QString::fromUtf8("—"));
        gpu_line_->setText("no NVML (nvidia driver not loaded)");
        gpu_strip_->set_fraction(0);
    }

    // thermals -- CPU package headlines, hottest sensor rides the subline
    const tmog::HwmonReading* hottest = 0;
    for (size_t i = 0; i < s->sensors.size(); ++i)
        if (s->sensors[i].kind == 't' &&
            (!hottest || s->sensors[i].value > hottest->value))
            hottest = &s->sensors[i];
    thermal_card_->value_label()->setText(
        QString::fromUtf8("%1 °C").arg(cpu_c, 0, 'f', 1));
    QString thermal_line;
    if (s->cpu_temp.ok)
        thermal_line = QString::fromUtf8("%1 · %2")
                           .arg(s->cpu_temp.chip.c_str())
                           .arg(s->cpu_temp.label.c_str());
    else if (hottest)
        thermal_line = QString::fromUtf8("hottest · %1 · %2")
                           .arg(hottest->chip.c_str())
                           .arg(hottest->label.c_str());
    else
        thermal_line = QString("no temperature sensors");
    if (s->cpu_temp.ok && hottest && hottest->value > s->cpu_temp.value_c)
        thermal_line += QString::fromUtf8(" · hot %1 °C %2")
                            .arg(hottest->value, 0, 'f', 1)
                            .arg(hottest->label.c_str());
    thermal_line_->setText(thermal_line);
    thermal_strip_->set_fraction(cpu_c / kTempScale);
}

} // namespace tmog_gui
