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

ThemeId g_current = THEME_TOKYO_NIGHT;

const Theme* palettes() {
    static Theme t[THEME_COUNT];
    static bool init = false;
    if (!init) {
        //                                    window    base      border    grid      text      muted     accent    acc_dim   accent2   sel_text
        t[THEME_TOKYO_NIGHT]       = make(0x1a1b26, 0x13141f, 0x2f354d, 0x222538, 0xc0caf5, 0x6b7394, 0x7aa2f7, 0x283457, 0xbb9af7, 0xecf2ff);
        t[THEME_TOKYO_NIGHT_STORM] = make(0x24283b, 0x1b1e2e, 0x3b4261, 0x292e42, 0xc0caf5, 0x737aa2, 0x7dcfff, 0x2e4a6b, 0xff7a93, 0xf0f8ff);
        t[THEME_SAKURA]            = make(0x1e1520, 0x140d16, 0x452c49, 0x2d1d30, 0xf6dff0, 0xa27aa0, 0xff7eb6, 0x6e2b52, 0xffd580, 0xfff0f7);
        t[THEME_CYBERPUNK]         = make(0x0d0e1a, 0x070812, 0x2d2450, 0x1a1633, 0xe2e8ff, 0x7f78a8, 0x00f0ff, 0x115c73, 0xff2a85, 0xeaffff);
        t[THEME_CATPPUCCIN]        = make(0x1e1e2e, 0x141421, 0x36364f, 0x26263a, 0xcdd6f4, 0x7f849c, 0xcba6f7, 0x4a3869, 0xfab387, 0xf5e0dc);
        t[THEME_EVA01]             = make(0x161021, 0x0f0a17, 0x3d2a5e, 0x261a3b, 0xe4daf2, 0x8f7aa8, 0x39ff14, 0x1f5e18, 0xff7b00, 0xecffe8);
        t[THEME_MIKU]              = make(0x0f171a, 0x091012, 0x1f3d42, 0x15272b, 0xd9f2f0, 0x6fa1a0, 0x39c5bb, 0x195e59, 0xff66aa, 0xebfffd);
        t[THEME_DRACULA]           = make(0x282a36, 0x1e1f29, 0x44475a, 0x323442, 0xf8f8f2, 0x6272a4, 0xbd93f9, 0x4a3c6b, 0xff79c6, 0xffffff);
        t[THEME_KANAGAWA]          = make(0x1f1f28, 0x16161d, 0x363646, 0x2a2a37, 0xdcd7ba, 0x727169, 0x7fb4ca, 0x2d4f67, 0xd27e99, 0xf2ecbc);
        t[THEME_NORD]              = make(0x2e3440, 0x242933, 0x434c5e, 0x353c4a, 0xeceff4, 0x7b88a1, 0x88c0d0, 0x3b5c6e, 0xb48ead, 0xf8fafc);
        t[THEME_DARK]              = make(0x141714, 0x0b0f0b, 0x2a362a, 0x1c241c, 0xd6e4d6, 0x7f9a7f, 0x35d07f, 0x1f6f4f, 0xd0a035, 0xeafff2);
        t[THEME_GREEN]             = make(0x041006, 0x000500, 0x11441c, 0x06230c, 0x33ff66, 0x1da34a, 0x33ff66, 0x0e5c26, 0xd0a035, 0xd9ffe4);
        t[THEME_AMBER]             = make(0x100a02, 0x070400, 0x4a3408, 0x221704, 0xffb000, 0xa06f10, 0xffb000, 0x6b4a06, 0x60c080, 0xffe9c0);
        t[THEME_BLUE]              = make(0x040a12, 0x000409, 0x123350, 0x081a2a, 0x4db8ff, 0x2f7aa8, 0x4db8ff, 0x0f4468, 0xd0a035, 0xe0f4ff);
        t[THEME_MONO]              = make(0x121212, 0x0a0a0a, 0x383838, 0x1e1e1e, 0xd8d8d8, 0x8a8a8a, 0xffffff, 0x555555, 0x909090, 0xffffff);
        t[THEME_LIGHT]             = make(0xf2f2ee, 0xffffff, 0xc4c8c0, 0xe4e6e0, 0x20241f, 0x6a756a, 0x0a8a4a, 0x9adbb8, 0xb07800, 0x0c2a1a);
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
    case THEME_TOKYO_NIGHT:       return "Tokyo Night";
    case THEME_TOKYO_NIGHT_STORM: return "Tokyo Night Storm";
    case THEME_SAKURA:            return "Sakura Anime";
    case THEME_CYBERPUNK:         return "Cyberpunk Neo";
    case THEME_CATPPUCCIN:        return "Catppuccin Mocha";
    case THEME_EVA01:             return "Eva-01";
    case THEME_MIKU:              return "Miku Cyber";
    case THEME_DRACULA:           return "Dracula";
    case THEME_KANAGAWA:          return "Kanagawa";
    case THEME_NORD:              return "Nord";
    case THEME_DARK:              return "Dark";
    case THEME_GREEN:             return "Green phosphor";
    case THEME_AMBER:             return "Amber phosphor";
    case THEME_BLUE:              return "Blue phosphor";
    case THEME_MONO:              return "Mono";
    case THEME_LIGHT:             return "Light";
    case THEME_COUNT: break;
    }
    return "?";
}

const char* theme_slug(ThemeId id) {
    switch (id) {
    case THEME_TOKYO_NIGHT:       return "tokyo-night";
    case THEME_TOKYO_NIGHT_STORM: return "tokyo-night-storm";
    case THEME_SAKURA:            return "sakura";
    case THEME_CYBERPUNK:         return "cyberpunk";
    case THEME_CATPPUCCIN:        return "catppuccin-mocha";
    case THEME_EVA01:             return "eva-01";
    case THEME_MIKU:              return "miku";
    case THEME_DRACULA:           return "dracula";
    case THEME_KANAGAWA:          return "kanagawa";
    case THEME_NORD:              return "nord";
    case THEME_DARK:              return "dark";
    case THEME_GREEN:             return "green-phosphor";
    case THEME_AMBER:             return "amber-phosphor";
    case THEME_BLUE:              return "blue-phosphor";
    case THEME_MONO:              return "mono";
    case THEME_LIGHT:             return "light";
    case THEME_COUNT: break;
    }
    return "tokyo-night";
}

ThemeId theme_from_slug(const std::string& slug) {
    for (int i = 0; i < THEME_COUNT; ++i)
        if (slug == theme_slug(static_cast<ThemeId>(i)))
            return static_cast<ThemeId>(i);
    return THEME_TOKYO_NIGHT;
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
            "  font-size: 13px; padding: 6px 4px; }"
            "QListWidget::item { padding: 9px 12px; color: %2;"
            "  margin: 2px 4px; border-radius: 6px; }"
            "QListWidget::item:hover { background: %8; color: %9; }"
            "QListWidget::item:selected { background: %3; color: %4;"
            "  border-left: 3px solid %4; font-weight: bold; }"
            "QPushButton { background: transparent; color: %2;"
            "  padding: 8px 12px; text-align: left; border-radius: 6px;"
            "  font-size: 12px; }"
            "QPushButton:hover { background: %8; color: %4; }"
            "QComboBox { background: %1; color: %9; border: 1px solid %6;"
            "  border-radius: 6px; padding: 5px 10px; min-width: 180px; }"
            "QComboBox:hover { border-color: %4; }"
            "QComboBox QAbstractItemView { background: %1; color: %9;"
            "  border: 1px solid %6; selection-background-color: %3;"
            "  selection-color: %4; }"
            "QTableWidget { background: %1; gridline-color: %5;"
            "  border: 1px solid %6; border-radius: 6px; }"
            "QHeaderView::section { background: %7; color: %2;"
            "  border: 0; border-bottom: 1px solid %6; padding: 6px;"
            "  font-weight: bold; }"
            "QLineEdit { background: %1; border: 1px solid %6;"
            "  padding: 5px 8px; border-radius: 6px; }"
            "QLineEdit:focus { border-color: %4; }"
            "QStatusBar { color: %2; font-size: 11px; }"
            "QLabel[muted=\"true\"] { color: %2; }"
            "QMenu { background: %1; color: %9; border: 1px solid %6;"
            "  border-radius: 6px; padding: 4px; }"
            "QMenu::item { padding: 6px 14px; border-radius: 4px; }"
            "QMenu::item:selected { background: %3; color: %4; }"
            "QScrollBar:vertical { background: %1; width: 10px;"
            "  border-radius: 5px; }"
            "QScrollBar::handle:vertical { background: %6;"
            "  border-radius: 4px; min-height: 24px; }"
            "QScrollBar::handle:vertical:hover { background: %4; }"
            "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }")
            .arg(t.base.name())          // %1
            .arg(t.muted.name())         // %2
            .arg(rgba(t.accent, 42))     // %3 nav-selected wash
            .arg(t.accent.name())        // %4
            .arg(t.grid.name())          // %5
            .arg(t.border.name())        // %6
            .arg(t.window.name())        // %7
            .arg(rgba(t.accent2, 26))    // %8 subtle hover wash
            .arg(t.text.name()));        // %9
}

void set_theme(ThemeId id, QApplication& app) {
    if (id < 0 || id >= THEME_COUNT)
        return;
    g_current = id;
    apply_theme(app);
}

} // namespace tmog_gui
