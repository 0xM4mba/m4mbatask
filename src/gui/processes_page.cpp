#include "gui/processes_page.h"

#include "gui/sampler.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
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

} // namespace

ProcessesPage::ProcessesPage(Sampler* sampler, QWidget* parent)
    : QWidget(parent), sampler_(sampler), sort_key_(tmog::SORT_CPU),
      descending_(true) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(8);

    QHBoxLayout* top = new QHBoxLayout;
    filter_ = new QLineEdit(this);
    filter_->setPlaceholderText("filter by name, command line, user, pid…");
    filter_->setClearButtonEnabled(true);
    top->addWidget(filter_, 1);
    count_ = new QLabel(this);
    count_->setStyleSheet("color: #7f9a7f;");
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

    connect(table_->horizontalHeader(), &QHeaderView::sectionClicked, this,
            &ProcessesPage::header_clicked);
    connect(filter_, &QLineEdit::textChanged, this, &ProcessesPage::refresh);
    connect(sampler_, &Sampler::sampled, this, &ProcessesPage::refresh);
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
    tmog::sort_rows(rows, sort_key_, descending_);

    table_->setUpdatesEnabled(false);
    table_->setRowCount(static_cast<int>(rows.size()));
    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const tmog::ProcessRow& r = rows[i];
        table_->setItem(i, COL_PID, cell(QString::number(r.pid), true));
        QTableWidgetItem* name =
            cell(QString::fromStdString(r.name), false);
        name->setToolTip(QString::fromStdString(r.cmdline));
        table_->setItem(i, COL_NAME, name);
        table_->setItem(i, COL_USER,
                        cell(QString::fromStdString(r.user), false));
        table_->setItem(i, COL_CPU,
                        cell(QString::number(r.cpu_pct, 'f', 1), true));
        table_->setItem(i, COL_MEM, cell(human_bytes(r.rss_bytes), true));
        table_->setItem(i, COL_THREADS,
                        cell(QString::number(r.threads), true));
        if (r.pid == selected_pid)
            table_->selectRow(i);
    }
    table_->setUpdatesEnabled(true);

    count_->setText(QString("%1 processes").arg(rows.size()));
}

} // namespace tmog_gui
