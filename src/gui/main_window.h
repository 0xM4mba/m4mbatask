#ifndef EVILDOJO_TMOG_GUI_MAIN_WINDOW_H
#define EVILDOJO_TMOG_GUI_MAIN_WINDOW_H

#include <QMainWindow>

class QLabel;
class QListWidget;
class QNetworkAccessManager;
class QPushButton;
class QStackedWidget;

namespace tmog_gui {

class Sampler;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    // smoke_ticks > 0: quit automatically after that many samples.
    explicit MainWindow(int smoke_ticks = 0, QWidget* parent = 0);

private slots:
    void on_sampled();
    void check_for_updates(bool silent = false);
    void export_snapshot();

private:
    void pick_colors(QWidget* anchor); // theme popup above the button
    void open_settings();              // modal dialog, same persisted keys
    void update_alert_badge();

    Sampler* sampler_;
    QListWidget* nav_;
    QStackedWidget* pages_;
    QLabel* status_;
    QLabel* alert_badge_;
    QPushButton* export_btn_;
    QPushButton* update_btn_;
    QNetworkAccessManager* net_;
    QString latest_tag_;
    QString latest_url_;
    QString latest_notes_;
    int smoke_ticks_;
    int ticks_seen_;
};

} // namespace tmog_gui

#endif
