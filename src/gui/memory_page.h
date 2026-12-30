#ifndef EVILDOJO_TMOG_GUI_MEMORY_PAGE_H
#define EVILDOJO_TMOG_GUI_MEMORY_PAGE_H

#include <QWidget>

class QLabel;

namespace tmog_gui {

class GraphWidget;
class MemBar; // stacked composition bar, defined in memory_page.cpp
class Sampler;

class MemoryPage : public QWidget {
    Q_OBJECT

public:
    explicit MemoryPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();

private:
    Sampler* sampler_;
    QLabel* header_;
    GraphWidget* graph_;
    MemBar* bar_;
    QLabel* legend_;
    QLabel* detail_;
    QLabel* psi_;
};

} // namespace tmog_gui

#endif
