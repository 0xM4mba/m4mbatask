#include "gui/processes_page.h"

#include "gui/app_settings.h"
#include "gui/sampler.h"
#include "gui/theme.h"

#include "core/actions.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace tmog_gui {

namespace {

enum Column { COL_PID, COL_NAME, COL_USER, COL_CPU, COL_MEM, COL_THREADS };

const tmog::SortKey kColumnKeys[] = {tmog::SORT_PID,  tmog::SORT_NAME,
                                     tmog::SORT_USER, tmog::SORT_CPU,
                                     tmog::SORT_MEM,  tmog::SORT_THREADS};

// cpu/mem/threads read best big-first; identity columns ascending.
bool default_descending(tmog::SortKey key) {
    return key == tmog::SORT_CPU || key == tmog::SORT_MEM ||
           key == tmog::SORT_THREADS;
}

QString human_bytes(unsigned long long bytes) {
    if (bytes >= 1024ULL * 1024 * 1024)
        return QString("%1 GiB").arg(bytes / (1024.0 * 1024 * 1024), 0, 'f', 1);
    return QString("%1 MiB").arg(bytes / (1024.0 * 1024), 0, 'f', 1);
}

QTableWidgetItem* cell(const QString& text, bool numeric) {
    QTableWidgetItem* item = new QTableWidgetItem(text);
    item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
    if (numeric)
        item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return item;
}

// The priority ladder, task-manager style names over nice values.
const struct {
    int nice;
    const char* label;
} kPriorities[] = {{-10, "High"},         {-5, "Above normal"},
                   {0, "Normal"},         {5, "Below normal"},
                   {10, "Low"},           {19, "Idle"}};

} // namespace

ProcessesPage::ProcessesPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler), sort_key_(tmog::SORT_CPU),
      descending_(true) {
    long sk = app_settings().get_int("proc_sort", tmog::SORT_CPU);
    if (sk >= 0 && sk <= tmog::SORT_STATE)
        sort_key_ = static_cast<tmog::SortKey>(sk);
    descending_ = app_settings().get_int(
                      "proc_desc", default_descending(sort_key_) ? 1 : 0) != 0;

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(8);

    QHBoxLayout* top = new QHBoxLayout;
    filter_ = new QLineEdit(this);
    filter_->setPlaceholderText("filter by name, command line, user, pid…");
    filter_->setClearButtonEnabled(true);
    top->addWidget(filter_, 1);
    tree_ = new QCheckBox("Tree", this);
    tree_->setToolTip("Group processes under their parents (filtered-out "
                      "parents float their children to the top level)");
    top->addWidget(tree_);
    follow_ = new QCheckBox("Follow", this);
    follow_->setToolTip("Keep the selected process scrolled into view as "
                        "the list resorts");
    top->addWidget(follow_);
    count_ = new QLabel(this);
    count_->setProperty("muted", true);
    top->addWidget(count_);
    layout->addLayout(top);

    table_ = new QTableWidget(this);
    table_->setColumnCount(6);
    QStringList headers;
    headers << "PID" << "Name" << "User" << "CPU %" << "Memory" << "Thr";
    table_->setHorizontalHeaderLabels(headers);
    table_->verticalHeader()->setVisible(false);
    table_->setShowGrid(false);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSortingEnabled(false); // sorting is the core model's job
    table_->horizontalHeader()->setSectionsClickable(true);
    table_->horizontalHeader()->setHighlightSections(false);
    table_->horizontalHeader()->setSectionResizeMode(COL_NAME,
                                                     QHeaderView::Stretch);
    table_->setColumnWidth(COL_PID, 70);
    table_->setColumnWidth(COL_USER, 100);
    table_->setColumnWidth(COL_CPU, 70);
    table_->setColumnWidth(COL_MEM, 90);
    table_->setColumnWidth(COL_THREADS, 50);
    layout->addWidget(table_, 1);

    // restore before the toggled->refresh connects, so this fires nothing
    tree_->setChecked(app_settings().get_int("proc_tree", 0) != 0);
    follow_->setChecked(app_settings().get_int("proc_follow", 0) != 0);

    table_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table_, &QTableWidget::customContextMenuRequested, this,
            &ProcessesPage::context_menu);
    connect(table_->horizontalHeader(), &QHeaderView::sectionClicked, this,
            &ProcessesPage::header_clicked);
    connect(filter_, &QLineEdit::textChanged, this, &ProcessesPage::refresh);
    connect(tree_, &QCheckBox::toggled, this, &ProcessesPage::refresh);
    connect(follow_, &QCheckBox::toggled, this, &ProcessesPage::refresh);
    connect(tree_, &QCheckBox::toggled, this, [](bool on) {
        app_settings().set_int("proc_tree", on ? 1 : 0);
        save_app_settings();
    });
    connect(follow_, &QCheckBox::toggled, this, [](bool on) {
        app_settings().set_int("proc_follow", on ? 1 : 0);
        save_app_settings();
    });
    connect(sampler_, &Sampler::sampled, this, &ProcessesPage::refresh);
}

int ProcessesPage::pid_at(const QPoint& pos) const {
    QTableWidgetItem* item = table_->itemAt(pos);
    if (!item)
        return -1;
    return table_->item(item->row(), COL_PID)->text().toInt();
}

const tmog::ProcessRow* ProcessesPage::row_for_pid(int pid) const {
    for (size_t i = 0; i < sampler_->rows.size(); ++i)
        if (sampler_->rows[i].pid == pid)
            return &sampler_->rows[i];
    return 0;
}

void ProcessesPage::context_menu(const QPoint& pos) {
    int pid = pid_at(pos);
    if (pid <= 0)
        return;
    const tmog::ProcessRow* row = row_for_pid(pid);
    QString name = row ? QString::fromStdString(row->name)
                       : QString::number(pid);
    bool stopped = row && (row->state == 'T' || row->state == 't');

    // report failures next to the verb that caused them
    struct Report {
        QWidget* parent;
        void operator()(const QString& what, const tmog::ActionResult& r) {
            if (!r.ok)
                QMessageBox::warning(
                    parent, "evildojo-tmog",
                    QString("%1 failed: %2")
                        .arg(what)
                        .arg(QString::fromStdString(r.message)));
        }
    } report = {this};

    QMenu menu(this);
    QAction* act_term =
        menu.addAction(QString("End task  —  %1 (%2)").arg(name).arg(pid));
    QAction* act_kill = menu.addAction("Force kill (SIGKILL)");
    menu.addSeparator();
    QAction* act_susp = menu.addAction("Suspend");
    QAction* act_resm = menu.addAction("Resume");
    act_susp->setEnabled(!stopped);
    act_resm->setEnabled(stopped);
    menu.addSeparator();

    QMenu* prio = menu.addMenu("Set priority");
    for (size_t i = 0; i < sizeof kPriorities / sizeof kPriorities[0]; ++i) {
        QAction* a = prio->addAction(QString("%1 (nice %2)")
                                         .arg(kPriorities[i].label)
                                         .arg(kPriorities[i].nice));
        a->setCheckable(true);
        if (row && row->nice == kPriorities[i].nice)
            a->setChecked(true);
        int nice_value = kPriorities[i].nice;
        connect(a, &QAction::triggered, this, [this, pid, nice_value, report]() {
            Report rep = report;
            rep(QString("Set priority (nice %1)").arg(nice_value),
                tmog::set_nice(pid, nice_value));
        });
    }

    menu.addSeparator();
    QAction* act_copy = menu.addAction("Copy command line");

    QAction* chosen = menu.exec(table_->viewport()->mapToGlobal(pos));
    if (!chosen)
        return;
    if (chosen == act_term)
        report("End task", tmog::terminate_process(pid));
    else if (chosen == act_kill)
        report("Force kill", tmog::kill_process(pid));
    else if (chosen == act_susp)
        report("Suspend", tmog::suspend_process(pid));
    else if (chosen == act_resm)
        report("Resume", tmog::resume_process(pid));
    else if (chosen == act_copy && row)
        QApplication::clipboard()->setText(
            QString::fromStdString(row->cmdline));
}

void ProcessesPage::header_clicked(int column) {
    if (column < 0 || column > COL_THREADS)
        return;
    tmog::SortKey key = kColumnKeys[column];
    if (key == sort_key_)
        descending_ = !descending_;
    else {
        sort_key_ = key;
        descending_ = default_descending(key);
    }
    app_settings().set_int("proc_sort", sort_key_);
    app_settings().set_int("proc_desc", descending_ ? 1 : 0);
    save_app_settings();
    refresh();
}

void ProcessesPage::refresh() {
    // remember selection by pid, not by row index
    int selected_pid = -1;
    QList<QTableWidgetItem*> sel = table_->selectedItems();
    if (!sel.isEmpty())
        selected_pid = table_->item(sel.first()->row(), COL_PID)
                           ->text()
                           .toInt();

    std::vector<tmog::ProcessRow> rows = tmog::filter_rows(
        sampler_->rows, filter_->text().toStdString());
    if (tree_->isChecked())
        rows = tmog::tree_rows(rows, sort_key_, descending_);
    else
        tmog::sort_rows(rows, sort_key_, descending_);

    int selected_row = -1;
    table_->setUpdatesEnabled(false);
    table_->setRowCount(static_cast<int>(rows.size()));
    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const tmog::ProcessRow& r = rows[i];
        table_->setItem(i, COL_PID, cell(QString::number(r.pid), true));
        QString display = QString::fromStdString(r.name);
        if (r.depth > 0)
            display = QString((r.depth - 1) * 3, QChar(' ')) +
                      QString::fromUtf8("└─ ") + display;
        QTableWidgetItem* name = cell(display, false);
        name->setToolTip(QString::fromStdString(r.cmdline));
        table_->setItem(i, COL_NAME, name);
        table_->setItem(i, COL_USER,
                        cell(QString::fromStdString(r.user), false));
        table_->setItem(i, COL_CPU,
                        cell(QString::number(r.cpu_pct, 'f', 1), true));
        table_->setItem(i, COL_MEM, cell(human_bytes(r.rss_bytes), true));
        table_->setItem(i, COL_THREADS,
                        cell(QString::number(r.threads), true));
        // make suspended and zombie processes visible at a glance
        if (r.state == 'T' || r.state == 't' || r.state == 'Z') {
            QColor tint = r.state == 'Z' ? QColor(0xd0, 0x50, 0x50)
                                         : QColor(0xd0, 0xb0, 0x35);
            for (int c = 0; c < table_->columnCount(); ++c)
                table_->item(i, c)->setForeground(tint);
        }
        if (r.pid == selected_pid) {
            table_->selectRow(i);
            selected_row = i;
        }
    }
    table_->setUpdatesEnabled(true);

    if (follow_->isChecked() && selected_row >= 0)
        table_->scrollToItem(table_->item(selected_row, COL_PID),
                             QAbstractItemView::PositionAtCenter);

    count_->setText(QString("%1 processes").arg(rows.size()));
}

} // namespace tmog_gui
