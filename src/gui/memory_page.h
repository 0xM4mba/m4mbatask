#ifndef EVILDOJO_TMOG_GUI_MEMORY_PAGE_H
#define EVILDOJO_TMOG_GUI_MEMORY_PAGE_H

#include <QWidget>

class QLabel;

namespace tmog_gui {

class GraphWidget;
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
    QLabel* detail_;
};

} // namespace tmog_gui

#endif
