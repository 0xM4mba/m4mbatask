#include "gui/main_window.h"

#include "gui/cpu_page.h"
#include "gui/disk_page.h"
#include "gui/memory_page.h"
#include "gui/net_page.h"
#include "gui/processes_page.h"
#include "gui/run.h"
#include "gui/sampler.h"
#include "gui/system_page.h"
#include "gui/theme.h"
#include "gui/thermals_page.h"

#include <QActionGroup>
#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QStackedWidget>
#include <QStatusBar>

#include <cstdio>

namespace tmog_gui {

MainWindow::MainWindow(int smoke_ticks, QWidget* parent)
    : QMainWindow(parent), smoke_ticks_(smoke_ticks), ticks_seen_(0) {
    setWindowTitle("evildojo-tmog");
    resize(1100, 720);

    QMenu* view = menuBar()->addMenu("&View");
    QMenu* themes = view->addMenu("&Theme");
    QActionGroup* group = new QActionGroup(this);
    group->setExclusive(true);
    for (int i = 0; i < THEME_COUNT; ++i) {
        QAction* a = themes->addAction(theme_name(static_cast<ThemeId>(i)));
        a->setCheckable(true);
        a->setActionGroup(group);
        a->setChecked(i == current_theme());
        connect(a, &QAction::triggered, this,
                [i]() { set_theme(static_cast<ThemeId>(i), *qApp); });
    }

    sampler_ = new Sampler(this);

    QWidget* central = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    nav_ = new QListWidget(central);
    nav_->setFixedWidth(150);
    nav_->addItem("CPU");
    nav_->addItem("Memory");
    nav_->addItem("Disks");
    nav_->addItem("Network");
    nav_->addItem("Thermals");
    nav_->addItem("Processes");
    nav_->addItem("System");
    layout->addWidget(nav_);

    pages_ = new QStackedWidget(central);
    pages_->addWidget(new CpuPage(sampler_, pages_));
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
    sampler_->start(1000);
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
    apply_theme(app);
    MainWindow window(smoke ? 3 : 0);
    window.show();
    int rc = app.exec();
    if (smoke && rc == 0)
        std::printf("gui-smoke PASSED (3 samples)\n");
    return rc;
}

} // namespace tmog_gui
