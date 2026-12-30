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
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

#include <cstdio>

namespace tmog_gui {

namespace {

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
    : QMainWindow(parent), smoke_ticks_(smoke_ticks), ticks_seen_(0) {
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
    layout->addWidget(pages_, 1);

    setCentralWidget(central);

    connect(nav_, &QListWidget::currentRowChanged, pages_,
            &QStackedWidget::setCurrentIndex);
    nav_->setCurrentRow(0);

    status_ = new QLabel(this);
    statusBar()->addPermanentWidget(status_, 1);

    connect(sampler_, &Sampler::sampled, this, &MainWindow::on_sampled);
    sampler_->start(static_cast<int>(saved_ms));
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
