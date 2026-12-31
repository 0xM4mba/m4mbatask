#include "gui/main_window.h"

#include "gui/app_settings.h"
#include "gui/cpu_page.h"
#include "gui/disk_page.h"
#include "gui/gpu_page.h"
#include "gui/memory_page.h"
#include "gui/net_page.h"
#include "gui/processes_page.h"
#include "gui/run.h"
#include "gui/sampler.h"
#include "gui/summary_page.h"
#include "gui/system_page.h"
#include "gui/theme.h"
#include "gui/thermals_page.h"

#include <QActionGroup>
#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTextStream>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <cstdio>

namespace tmog_gui {

namespace {

const char* const kAppVersion = "0.2.0";
const char* const kReleasesApi =
    "https://api.github.com/repos/0xM4mba/m4mbatask/releases/latest";
const char* const kReleasesPrefix =
    "https://github.com/0xM4mba/m4mbatask/releases";

// Compare dotted numeric versions (strips optional leading 'v').
int compare_versions(const QString& a_raw, const QString& b_raw) {
    QString a = a_raw.startsWith('v') || a_raw.startsWith('V') ? a_raw.mid(1) : a_raw;
    QString b = b_raw.startsWith('v') || b_raw.startsWith('V') ? b_raw.mid(1) : b_raw;
    QStringList pa = a.split('.');
    QStringList pb = b.split('.');
    int n = pa.size() > pb.size() ? pa.size() : pb.size();
    for (int i = 0; i < n; ++i) {
        int va = i < pa.size() ? pa[i].toInt() : 0;
        int vb = i < pb.size() ? pb[i].toInt() : 0;
        if (va != vb)
            return va < vb ? -1 : 1;
    }
    return 0;
}

QString find_app_icon_path() {
    QString exe_dir = QCoreApplication::applicationDirPath();
    const QString candidates[] = {
        exe_dir + "/../share/icons/hicolor/256x256/apps/M4mbaTask.png",
        exe_dir + "/packaging/M4mbaTask.png",
        exe_dir + "/M4mbaTask.png",
    };
    for (size_t i = 0; i < sizeof candidates / sizeof candidates[0]; ++i) {
        if (QFile::exists(candidates[i]))
            return candidates[i];
    }
    return QString();
}

// Minimal anime/cyberpunk-inspired brand header painted with the app
// logo and crisp theme-aware gradient accent lines.
class BrandHeader : public QWidget {
public:
    explicit BrandHeader(const QString& icon_path, QWidget* parent = 0)
        : QWidget(parent) {
        setFixedHeight(74);
        if (!icon_path.isEmpty())
            logo_ = QPixmap(icon_path);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const Theme& t = theme();

        p.fillRect(rect(), t.base);

        // Top accent glow line
        QLinearGradient grad(0, 0, width(), 0);
        grad.setColorAt(0.0, t.accent);
        grad.setColorAt(0.65, t.accent2);
        grad.setColorAt(1.0, QColor(t.accent2.red(), t.accent2.green(),
                                    t.accent2.blue(), 0));
        p.fillRect(QRectF(0, 0, width(), 2.5), grad);

        int text_x = 14;
        if (!logo_.isNull()) {
            const int sz = 44;
            QRect icon_rect(10, (height() - sz) / 2 + 1, sz, sz);
            p.drawPixmap(icon_rect,
                         logo_.scaled(sz, sz, Qt::KeepAspectRatio,
                                      Qt::SmoothTransformation));
            text_x = 60;
        }

        // Main title
        QFont f = font();
        f.setBold(true);
        f.setPointSize(11);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 0.5);
        p.setFont(f);
        p.setPen(t.accent);
        p.drawText(QRect(text_x, 14, width() - text_x - 6, 20),
                   Qt::AlignLeft | Qt::AlignVCenter, "M4mbaTask");

        f.setPointSize(7);
        f.setBold(false);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
        p.setFont(f);
        p.setPen(t.text);
        p.drawText(QRect(text_x, 34, width() - text_x - 6, 14),
                   Qt::AlignLeft | Qt::AlignVCenter, "MONITOR // 01");

        // Subtle anime katakana subtitle
        f.setPointSize(6);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 0.2);
        p.setFont(f);
        p.setPen(t.muted);
        p.drawText(QRect(text_x, 48, width() - text_x - 6, 14),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromUtf8("タスクマネージャー"));

        // Bottom subtle divider
        p.setPen(t.border);
        p.drawLine(12, height() - 1, width() - 12, height() - 1);
    }

private:
    QPixmap logo_;
};

} // namespace

MainWindow::MainWindow(int smoke_ticks, QWidget* parent)
    : QMainWindow(parent), net_(0), smoke_ticks_(smoke_ticks), ticks_seen_(0) {
    setWindowTitle("M4mbaTask");
    resize(1100, 720);

    // Load bundled app logo (AppImage share dir, local packaging dir, or icon theme)
    QString icon_path = find_app_icon_path();
    {
        QIcon icon;
        if (!icon_path.isEmpty())
            icon = QIcon(icon_path);
        if (icon.isNull())
            icon = QIcon::fromTheme("M4mbaTask");
        if (!icon.isNull())
            setWindowIcon(icon);
    }

    sampler_ = new Sampler(this);

    long saved_ms = app_settings().get_int("refresh_ms", 1000);
    if (saved_ms < 250)
        saved_ms = 250;
    if (saved_ms > 10000)
        saved_ms = 10000;

    QWidget* central = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // sidebar: page list on top, Settings + Colors at the bottom (the
    // TMOG arrangement — no menubar)
    QWidget* side = new QWidget(central);
    side->setFixedWidth(180);
    QVBoxLayout* sidev = new QVBoxLayout(side);
    sidev->setContentsMargins(0, 0, 0, 0);
    sidev->setSpacing(0);

    sidev->addWidget(new BrandHeader(icon_path, side));

    nav_ = new QListWidget(side);
    nav_->addItem("Summary");
    nav_->addItem("CPU");
    nav_->addItem("GPU");
    nav_->addItem("Memory");
    nav_->addItem("Disks");
    nav_->addItem("Network");
    nav_->addItem("Thermals");
    nav_->addItem("Processes");
    nav_->addItem("System");
    sidev->addWidget(nav_, 1);

    QPushButton* settings_btn = new QPushButton("⚙  Settings", side);
    QPushButton* colors_btn = new QPushButton("◈  Themes", side);
    settings_btn->setFlat(true);
    colors_btn->setFlat(true);
    connect(settings_btn, &QPushButton::clicked, this,
            [this]() { open_settings(); });
    connect(colors_btn, &QPushButton::clicked, this,
            [this, colors_btn]() { pick_colors(colors_btn); });
    sidev->addWidget(settings_btn);
    sidev->addWidget(colors_btn);
    layout->addWidget(side);

    pages_ = new QStackedWidget(central);
    pages_->addWidget(new SummaryPage(sampler_, pages_));
    pages_->addWidget(new CpuPage(sampler_, pages_));
    pages_->addWidget(new GpuPage(sampler_, pages_));
    pages_->addWidget(new MemoryPage(sampler_, pages_));
    pages_->addWidget(new DiskPage(sampler_, pages_));
    pages_->addWidget(new NetPage(sampler_, pages_));
    pages_->addWidget(new ThermalsPage(sampler_, pages_));
    pages_->addWidget(new ProcessesPage(sampler_, pages_));
    pages_->addWidget(new SystemPage(sampler_, pages_));

    // Right column: compact top utility bar with Check for Updates + pages
    QWidget* right = new QWidget(central);
    QVBoxLayout* rightv = new QVBoxLayout(right);
    rightv->setContentsMargins(0, 0, 0, 0);
    rightv->setSpacing(0);

    QWidget* topbar = new QWidget(right);
    topbar->setFixedHeight(36);
    QHBoxLayout* topbar_l = new QHBoxLayout(topbar);
    topbar_l->setContentsMargins(14, 4, 14, 4);
    topbar_l->setSpacing(8);

    QLabel* ver_lbl = new QLabel(QString("M4mbaTask · v%1").arg(kAppVersion), topbar);
    ver_lbl->setProperty("muted", true);
    topbar_l->addWidget(ver_lbl);

    alert_badge_ = new QLabel(topbar);
    alert_badge_->hide();
    topbar_l->addWidget(alert_badge_);

    topbar_l->addStretch(1);

    export_btn_ = new QPushButton("📸  Export", topbar);
    export_btn_->setFlat(true);
    export_btn_->setCursor(Qt::PointingHandCursor);
    export_btn_->setToolTip("Save system snapshot (Ctrl+E)");
    connect(export_btn_, &QPushButton::clicked, this,
            &MainWindow::export_snapshot);
    topbar_l->addWidget(export_btn_);

    update_btn_ = new QPushButton("⟳  Check for Updates", topbar);
    update_btn_->setFlat(true);
    update_btn_->setCursor(Qt::PointingHandCursor);
    update_btn_->setToolTip("Check GitHub Releases for updates (Ctrl+U)");
    connect(update_btn_, &QPushButton::clicked, this,
            [this]() { check_for_updates(false); });
    topbar_l->addWidget(update_btn_);

    rightv->addWidget(topbar);
    rightv->addWidget(pages_, 1);
    layout->addWidget(right, 1);

    setCentralWidget(central);

    net_ = new QNetworkAccessManager(this);

    // Keyboard shortcuts: Ctrl+1..9 for pages, Ctrl+E export, Ctrl+U updates, Ctrl+, settings
    for (int i = 0; i < pages_->count() && i < 9; ++i) {
        QShortcut* sc = new QShortcut(QKeySequence(QString("Ctrl+%1").arg(i + 1)), this);
        connect(sc, &QShortcut::activated, this, [this, i]() {
            nav_->setCurrentRow(i);
        });
    }
    connect(new QShortcut(QKeySequence("Ctrl+E"), this), &QShortcut::activated,
            this, &MainWindow::export_snapshot);
    connect(new QShortcut(QKeySequence("Ctrl+U"), this), &QShortcut::activated,
            this, [this]() { check_for_updates(false); });
    connect(new QShortcut(QKeySequence("Ctrl+,"), this), &QShortcut::activated,
            this, [this]() { open_settings(); });

    connect(nav_, &QListWidget::currentRowChanged, pages_,
            &QStackedWidget::setCurrentIndex);
    nav_->setCurrentRow(0);

    status_ = new QLabel(this);
    statusBar()->addPermanentWidget(status_, 1);

    connect(sampler_, &Sampler::sampled, this, &MainWindow::on_sampled);
    sampler_->start(static_cast<int>(saved_ms));

    // Silent background update check on normal launch
    if (smoke_ticks_ == 0)
        check_for_updates(true);
}

void MainWindow::check_for_updates(bool silent) {
    if (!net_)
        return;

    if (!silent) {
        update_btn_->setEnabled(false);
        update_btn_->setText("⟳  Checking...");
    }

    QUrl api_url(QString::fromLatin1(kReleasesApi));
    QNetworkRequest req(api_url);
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setRawHeader("User-Agent", "M4mbaTask-Updater");

    QNetworkReply* reply = net_->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, silent]() {
        reply->deleteLater();
        update_btn_->setEnabled(true);

        if (reply->error() != QNetworkReply::NoError) {
            update_btn_->setText("⟳  Check for Updates");
            if (!silent) {
                QMessageBox::information(
                    this, "M4mbaTask Updates",
                    "Could not reach GitHub Releases right now.\n\n"
                    "You can check manually at:\n"
                    "https://github.com/0xM4mba/m4mbatask/releases");
            }
            return;
        }

        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) {
            update_btn_->setText("⟳  Check for Updates");
            return;
        }
        QJsonObject obj = doc.object();
        QString tag = obj.value("tag_name").toString().trimmed();
        QString html_url = obj.value("html_url").toString().trimmed();
        QString notes = obj.value("body").toString().trimmed();

        if (tag.isEmpty() || !html_url.startsWith(kReleasesPrefix)) {
            update_btn_->setText("⟳  Check for Updates");
            if (!silent) {
                QMessageBox::information(
                    this, "M4mbaTask Updates",
                    QString("You're on the latest version (v%1).").arg(kAppVersion));
            }
            return;
        }

        latest_tag_ = tag;
        latest_url_ = html_url;
        latest_notes_ = notes;

        if (compare_versions(tag, kAppVersion) > 0) {
            update_btn_->setText(QString("✦  Update Available (%1)").arg(tag));
            const Theme& t = theme();
            update_btn_->setStyleSheet(
                QString("QPushButton { color: %1; font-weight: bold;"
                        "  border: 1px solid %1; border-radius: 6px;"
                        "  padding: 4px 10px; }")
                    .arg(t.accent.name()));

            if (!silent) {
                QMessageBox box(this);
                box.setWindowTitle("Update Available — M4mbaTask");
                box.setText(QString("A new version of M4mbaTask is available: <b>%1</b><br>"
                                    "Current version: v%2")
                                .arg(tag.toHtmlEscaped())
                                .arg(kAppVersion));
                if (!notes.isEmpty())
                    box.setInformativeText(notes.left(600));
                QPushButton* dl =
                    box.addButton("Open Download Page", QMessageBox::AcceptRole);
                box.addButton("Later", QMessageBox::RejectRole);
                box.exec();
                if (box.clickedButton() == dl)
                    QDesktopServices::openUrl(QUrl(html_url));
            }
        } else {
            update_btn_->setText("⟳  Check for Updates");
            update_btn_->setStyleSheet(QString());
            if (!silent) {
                QMessageBox::information(
                    this, "M4mbaTask Updates",
                    QString("M4mbaTask is up to date! (v%1)").arg(kAppVersion));
            }
        }
    });
}

void MainWindow::pick_colors(QWidget* anchor) {
    // built fresh per click so the checkmark tracks changes made in the
    // Settings dialog too
    QMenu menu(anchor);
    QActionGroup group(&menu);
    group.setExclusive(true);
    for (int i = 0; i < THEME_COUNT; ++i) {
        QAction* a = menu.addAction(theme_name(static_cast<ThemeId>(i)));
        a->setCheckable(true);
        a->setActionGroup(&group);
        a->setChecked(i == current_theme());
        connect(a, &QAction::triggered, this, [i]() {
            set_theme(static_cast<ThemeId>(i), *qApp);
            app_settings().set("theme", theme_slug(static_cast<ThemeId>(i)));
            save_app_settings();
        });
    }
    menu.exec(
        anchor->mapToGlobal(QPoint(0, -menu.sizeHint().height() - 2)));
}

void MainWindow::open_settings() {
    QDialog dlg(this);
    dlg.setWindowTitle("Settings");
    QFormLayout* form = new QFormLayout(&dlg);

    QComboBox* theme_box = new QComboBox(&dlg);
    for (int i = 0; i < THEME_COUNT; ++i)
        theme_box->addItem(theme_name(static_cast<ThemeId>(i)));
    theme_box->setCurrentIndex(current_theme());
    form->addRow("Theme", theme_box);

    static const int kRates[] = {500, 1000, 2000};
    long cur_ms = app_settings().get_int("refresh_ms", 1000);
    QComboBox* rate_box = new QComboBox(&dlg);
    int cur_row = 1; // default 1 s if the saved value is not on the list
    for (size_t i = 0; i < sizeof kRates / sizeof kRates[0]; ++i) {
        rate_box->addItem(QString("%1 s").arg(kRates[i] / 1000.0));
        if (kRates[i] == cur_ms)
            cur_row = static_cast<int>(i);
    }
    rate_box->setCurrentIndex(cur_row);
    form->addRow("Refresh rate", rate_box);

    QDialogButtonBox* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() != QDialog::Accepted)
        return;

    ThemeId id = static_cast<ThemeId>(theme_box->currentIndex());
    set_theme(id, *qApp);
    app_settings().set("theme", theme_slug(id));
    int ms = kRates[rate_box->currentIndex()];
    sampler_->set_interval(ms);
    app_settings().set_int("refresh_ms", ms);
    save_app_settings();
}

void MainWindow::update_alert_badge() {
    QStringList alerts;
    if (sampler_->cpu_total_pct >= 90.0)
        alerts << QString("CPU %1%").arg(sampler_->cpu_total_pct, 0, 'f', 0);
    if (sampler_->mem.ok && tmog::mem_used_pct(sampler_->mem) >= 90.0)
        alerts << QString("RAM %1%").arg(tmog::mem_used_pct(sampler_->mem), 0, 'f', 0);
    double temp = sampler_->cpu_temp.ok ? sampler_->cpu_temp.value_c : sampler_->hottest_c;
    if (temp >= 85.0)
        alerts << QString("TEMP %1°C").arg(temp, 0, 'f', 0);

    if (alerts.isEmpty()) {
        alert_badge_->hide();
        return;
    }
    alert_badge_->setText("⚠ " + alerts.join(" · "));
    alert_badge_->setStyleSheet(
        "background: rgba(255, 85, 114, 0.2); color: #ff7a93;"
        "border: 1px solid #ff7a93; border-radius: 6px;"
        "padding: 2px 8px; font-weight: bold; font-size: 11px;");
    alert_badge_->show();
}

void MainWindow::export_snapshot() {
    QString ts = QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
    QString path = QDir::homePath() + "/M4mbaTask-snapshot-" + ts + ".txt";
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Snapshot",
                             "Could not write snapshot to:\n" + path);
        return;
    }

    QTextStream out(&f);
    out << "M4mbaTask v" << kAppVersion << " System Snapshot\n";
    out << "Generated: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n";
    out << "Host: " << QString::fromStdString(sampler_->sysinfo.hostname)
        << " (" << QString::fromStdString(sampler_->sysinfo.distro)
        << ", linux " << QString::fromStdString(sampler_->sysinfo.kernel) << ")\n\n";

    out << "CPU: " << QString::number(sampler_->cpu_total_pct, 'f', 1) << "%\n";
    if (sampler_->cpuinfo.ok)
        out << "CPU Model: " << QString::fromStdString(sampler_->cpuinfo.model_name)
            << " (" << sampler_->cpuinfo.physical_cores << "c/"
            << sampler_->cpuinfo.logical_cpus << "t)\n";
    if (sampler_->cpu_temp.ok)
        out << "CPU Temp: " << QString::number(sampler_->cpu_temp.value_c, 'f', 1) << " C\n";

    if (sampler_->mem.ok) {
        out << "Memory: " << QString::number(tmog::mem_used_pct(sampler_->mem), 'f', 1)
            << "% used (" << (sampler_->mem.total_kib / 1024) << " MiB total)\n";
    }
    if (sampler_->gpu.ok) {
        out << "GPU: " << QString::fromStdString(sampler_->gpu.name)
            << " [" << QString::fromStdString(sampler_->gpu.source) << "]"
            << " — " << QString::number(sampler_->gpu.busy_pct, 'f', 1) << "% busy"
            << ", VRAM " << QString::number(sampler_->gpu.vram_pct, 'f', 1) << "%";
        if (sampler_->gpu.temp_c > 0)
            out << ", " << QString::number(sampler_->gpu.temp_c, 'f', 0) << " C";
        if (sampler_->gpu.power_w > 0)
            out << ", " << QString::number(sampler_->gpu.power_w, 'f', 1) << " W";
        out << "\n";
    }
    if (sampler_->load.ok) {
        out << "Load Avg: " << sampler_->load.one << " "
            << sampler_->load.five << " " << sampler_->load.fifteen << "\n";
    }

    if (!sampler_->rows.empty()) {
        std::vector<tmog::ProcessRow> sorted = sampler_->rows;
        std::sort(sorted.begin(), sorted.end(),
                  [](const tmog::ProcessRow& a, const tmog::ProcessRow& b) {
                      return a.cpu_pct > b.cpu_pct;
                  });
        out << "\nTop 15 Processes by CPU:\n";
        size_t limit = sorted.size() < 15 ? sorted.size() : 15;
        for (size_t i = 0; i < limit; ++i) {
            const tmog::ProcessRow& r = sorted[i];
            out << "  PID " << r.pid << "  "
                << QString::number(r.cpu_pct, 'f', 1) << "% CPU  "
                << (r.rss_bytes / (1024ULL * 1024ULL)) << " MiB  "
                << QString::fromStdString(r.name) << "\n";
        }
    }
    f.close();

    QMessageBox::information(this, "Export Snapshot",
                             "Snapshot saved to:\n" + path);
}

void MainWindow::on_sampled() {
    QString s;
    if (!sampler_->rows.empty())
        s += QString("%1 processes").arg(sampler_->rows.size());
    if (sampler_->load.ok)
        s += QString("   ·   load %1").arg(sampler_->load.one, 0, 'f', 2);
    if (sampler_->uptime.ok) {
        long up = static_cast<long>(sampler_->uptime.uptime_s);
        s += QString("   ·   up %1d %2:%3")
                 .arg(up / 86400)
                 .arg((up % 86400) / 3600, 2, 10, QChar('0'))
                 .arg((up % 3600) / 60, 2, 10, QChar('0'));
    }
    status_->setText(s);
    update_alert_badge();

    if (smoke_ticks_ > 0) {
        ++ticks_seen_;
        if (ticks_seen_ == 1) // every palette must survive a full restyle
            for (int i = 0; i < THEME_COUNT; ++i)
                set_theme(static_cast<ThemeId>(i), *qApp);
        if (ticks_seen_ >= smoke_ticks_)
            QApplication::quit();
    }
}

int run(int& argc, char** argv, bool smoke) {
    QApplication app(argc, argv);
    set_theme(theme_from_slug(app_settings().get("theme", "tokyo-night")), app);
    MainWindow window(smoke ? 3 : 0);
    window.show();
    int rc = app.exec();
    if (smoke && rc == 0)
        std::printf("gui-smoke PASSED (3 samples)\n");
    return rc;
}

} // namespace tmog_gui
