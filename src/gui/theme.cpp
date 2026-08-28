#include "gui/theme.h"

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

namespace tmog_gui {

namespace {

QColor rgb(unsigned int v) {
    return QColor((v >> 16) & 0xff, (v >> 8) & 0xff, v & 0xff);
}

Theme make(unsigned int window, unsigned int base, unsigned int border,
           unsigned int grid, unsigned int text, unsigned int muted,
           unsigned int accent, unsigned int accent_dim,
           unsigned int accent2, unsigned int sel_text) {
    Theme t;
    t.window = rgb(window);
    t.base = rgb(base);
    t.border = rgb(border);
    t.grid = rgb(grid);
    t.text = rgb(text);
    t.muted = rgb(muted);
    t.accent = rgb(accent);
    t.accent_dim = rgb(accent_dim);
    t.accent2 = rgb(accent2);
    t.sel_text = rgb(sel_text);
    return t;
}

ThemeId g_current = THEME_DARK;

const Theme* palettes() {
    static Theme t[THEME_COUNT];
    static bool init = false;
    if (!init) {
        //                   window    base      border    grid      text      muted     accent    acc_dim   accent2   sel_text
        t[THEME_DARK]  = make(0x141714, 0x0b0f0b, 0x2a362a, 0x1c241c, 0xd6e4d6, 0x7f9a7f, 0x35d07f, 0x1f6f4f, 0xd0a035, 0xeafff2);
        t[THEME_GREEN] = make(0x041006, 0x000500, 0x11441c, 0x06230c, 0x33ff66, 0x1da34a, 0x33ff66, 0x0e5c26, 0xd0a035, 0xd9ffe4);
        t[THEME_AMBER] = make(0x100a02, 0x070400, 0x4a3408, 0x221704, 0xffb000, 0xa06f10, 0xffb000, 0x6b4a06, 0x60c080, 0xffe9c0);
        t[THEME_BLUE]  = make(0x040a12, 0x000409, 0x123350, 0x081a2a, 0x4db8ff, 0x2f7aa8, 0x4db8ff, 0x0f4468, 0xd0a035, 0xe0f4ff);
        t[THEME_MONO]  = make(0x121212, 0x0a0a0a, 0x383838, 0x1e1e1e, 0xd8d8d8, 0x8a8a8a, 0xffffff, 0x555555, 0x909090, 0xffffff);
        t[THEME_LIGHT] = make(0xf2f2ee, 0xffffff, 0xc4c8c0, 0xe4e6e0, 0x20241f, 0x6a756a, 0x0a8a4a, 0x9adbb8, 0xb07800, 0x0c2a1a);
        init = true;
    }
    return t;
}

QString rgba(const QColor& c, int alpha) {
    return QString("rgba(%1,%2,%3,%4)")
        .arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha);
}

} // namespace

const Theme& theme() { return palettes()[g_current]; }

ThemeId current_theme() { return g_current; }

const char* theme_name(ThemeId id) {
    switch (id) {
    case THEME_DARK:  return "Dark";
    case THEME_GREEN: return "Green phosphor";
    case THEME_AMBER: return "Amber phosphor";
    case THEME_BLUE:  return "Blue phosphor";
    case THEME_MONO:  return "Mono";
    case THEME_LIGHT: return "Light";
    case THEME_COUNT: break;
    }
    return "?";
}

const char* theme_slug(ThemeId id) {
    switch (id) {
    case THEME_DARK:  return "dark";
    case THEME_GREEN: return "green-phosphor";
    case THEME_AMBER: return "amber-phosphor";
    case THEME_BLUE:  return "blue-phosphor";
    case THEME_MONO:  return "mono";
    case THEME_LIGHT: return "light";
    case THEME_COUNT: break;
    }
    return "dark";
}

ThemeId theme_from_slug(const std::string& slug) {
    for (int i = 0; i < THEME_COUNT; ++i)
        if (slug == theme_slug(static_cast<ThemeId>(i)))
            return static_cast<ThemeId>(i);
    return THEME_DARK;
}

void apply_theme(QApplication& app) {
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
    p.setColor(QPalette::HighlightedText, t.sel_text);
    p.setColor(QPalette::ToolTipBase, t.base);
    p.setColor(QPalette::ToolTipText, t.text);
    p.setColor(QPalette::PlaceholderText, t.muted);
    p.setColor(QPalette::Disabled, QPalette::WindowText, t.muted);
    p.setColor(QPalette::Disabled, QPalette::Text, t.muted);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, t.muted);
    app.setPalette(p);

    app.setStyleSheet(
        QString(
            "QListWidget { background: %1; border: 0; outline: 0;"
            "  font-size: 14px; }"
            "QListWidget::item { padding: 10px 14px; color: %2; }"
            "QListWidget::item:selected { background: %3; color: %4;"
            "  border-left: 3px solid %4; }"
            "QTableWidget { background: %1; gridline-color: %5;"
            "  border: 1px solid %6; }"
            "QHeaderView::section { background: %7; color: %2;"
            "  border: 0; border-bottom: 1px solid %6; padding: 5px; }"
            "QLineEdit { background: %1; border: 1px solid %6;"
            "  padding: 5px; border-radius: 2px; }"
            "QStatusBar { color: %2; }"
            "QLabel[muted=\"true\"] { color: %2; }"
            "QScrollBar:vertical { background: %1; width: 10px; }"
            "QScrollBar::handle:vertical { background: %6;"
            "  border-radius: 4px; min-height: 24px; }"
            "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }")
            .arg(t.base.name())          // %1
            .arg(t.muted.name())         // %2
            .arg(rgba(t.accent, 36))     // %3 nav-selected wash
            .arg(t.accent.name())        // %4
            .arg(t.grid.name())          // %5
            .arg(t.border.name())        // %6
            .arg(t.window.name()));      // %7
}

void set_theme(ThemeId id, QApplication& app) {
    if (id < 0 || id >= THEME_COUNT)
        return;
    g_current = id;
    apply_theme(app);
}

} // namespace tmog_gui
