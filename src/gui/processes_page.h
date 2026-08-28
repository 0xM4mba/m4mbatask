#ifndef EVILDOJO_TMOG_GUI_PROCESSES_PAGE_H
#define EVILDOJO_TMOG_GUI_PROCESSES_PAGE_H

#include "core/process_table.h"

#include <QWidget>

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

private:
    Sampler* sampler_;
    QLineEdit* filter_;
    QTableWidget* table_;
    QLabel* count_;
    tmog::SortKey sort_key_;
    bool descending_;
};

} // namespace tmog_gui

#endif
