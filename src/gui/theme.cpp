#include "gui/theme.h"

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

namespace tmog_gui {

const Theme& theme() {
    static Theme t;
    static bool init = false;
    if (!init) {
        t.window     = QColor(0x14, 0x17, 0x14);
        t.base       = QColor(0x0b, 0x0f, 0x0b);
        t.border     = QColor(0x2a, 0x36, 0x2a);
        t.grid       = QColor(0x1c, 0x24, 0x1c);
        t.text       = QColor(0xd6, 0xe4, 0xd6);
        t.muted      = QColor(0x7f, 0x9a, 0x7f);
        t.accent     = QColor(0x35, 0xd0, 0x7f);
        t.accent_dim = QColor(0x1f, 0x6f, 0x4f);
        init = true;
    }
    return t;
}

void apply_dark_theme(QApplication& app) {
    const Theme& t = theme();
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette p;
    p.setColor(QPalette::Window, t.window);
    p.setColor(QPalette::WindowText, t.text);
    p.setColor(QPalette::Base, t.base);
    p.setColor(QPalette::AlternateBase, t.window);
    p.setColor(QPalette::Text, t.text);
    p.setColor(QPalette::Button, t.window);
    p.setColor(QPalette::ButtonText, t.text);
    p.setColor(QPalette::Highlight, t.accent_dim);
    p.setColor(QPalette::HighlightedText, QColor(0xea, 0xff, 0xf2));
    p.setColor(QPalette::ToolTipBase, t.base);
    p.setColor(QPalette::ToolTipText, t.text);
    p.setColor(QPalette::PlaceholderText, t.muted);
    app.setPalette(p);

    app.setStyleSheet(
        "QListWidget { background: #0b0f0b; border: 0; outline: 0;"
        "  font-size: 14px; }"
        "QListWidget::item { padding: 10px 14px; color: #7f9a7f; }"
        "QListWidget::item:selected { background: #16241a; color: #35d07f;"
        "  border-left: 3px solid #35d07f; }"
        "QTableWidget { background: #0b0f0b; gridline-color: #162016;"
        "  border: 1px solid #2a362a; }"
        "QHeaderView::section { background: #121712; color: #7f9a7f;"
        "  border: 0; border-bottom: 1px solid #2a362a; padding: 5px; }"
        "QLineEdit { background: #0b0f0b; border: 1px solid #2a362a;"
        "  padding: 5px; border-radius: 2px; }"
        "QStatusBar { color: #7f9a7f; }"
        "QScrollBar:vertical { background: #0b0f0b; width: 10px; }"
        "QScrollBar::handle:vertical { background: #2a362a;"
        "  border-radius: 4px; min-height: 24px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }");
}

} // namespace tmog_gui
