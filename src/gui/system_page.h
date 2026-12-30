#ifndef EVILDOJO_TMOG_GUI_SYSTEM_PAGE_H
#define EVILDOJO_TMOG_GUI_SYSTEM_PAGE_H

#include <QWidget>

class QLabel;

namespace tmog_gui {

class Sampler;

// Static inventory plus the handful of live counters that belong here.
class SystemPage : public QWidget {
    Q_OBJECT

public:
    explicit SystemPage(Sampler* sampler, QWidget* parent = 0);

private slots:
    void refresh();

private:
    Sampler* sampler_;
    QLabel* uptime_;
    QLabel* load_;
    QLabel* tasks_;
};

} // namespace tmog_gui

#endif
