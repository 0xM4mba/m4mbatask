#ifndef EVILDOJO_TMOG_GUI_PROCESSES_PAGE_H
#define EVILDOJO_TMOG_GUI_PROCESSES_PAGE_H

#include "core/process_table.h"

#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QTableWidget;

namespace tmog_gui {

class Sampler;

class ProcessesPage : public QWidget {
    Q_OBJECT

public:
    explicit ProcessesPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();
    void header_clicked(int column);
    void context_menu(const QPoint& pos);

private:
    // pid of the row under the cursor/selection, or -1.
    int pid_at(const QPoint& pos) const;
    const tmog::ProcessRow* row_for_pid(int pid) const;

    Sampler* sampler_;
    QLineEdit* filter_;
    QCheckBox* tree_;
    QCheckBox* follow_;
    QTableWidget* table_;
    QLabel* count_;
    tmog::SortKey sort_key_;
    bool descending_;
};

} // namespace tmog_gui

#endif
