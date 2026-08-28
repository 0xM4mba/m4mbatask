#ifndef EVILDOJO_TMOG_GUI_THEME_H
#define EVILDOJO_TMOG_GUI_THEME_H

#include <QColor>

#include <string>

class QApplication;

namespace tmog_gui {

// Palette roles shared by the custom-painted widgets and the generated
// application stylesheet. Muted body labels opt in with
// setProperty("muted", true) so a theme switch restyles them too.
struct Theme {
    QColor window, base, border, grid, text, muted, accent, accent_dim;
    QColor accent2;  // secondary graph trace (write/tx, zfs arc segment)
    QColor sel_text; // text on the accent_dim selection background
};

enum ThemeId {
    THEME_DARK, // green-tinted dark, the default
    THEME_GREEN, // P1 CRT phosphor
    THEME_AMBER, // P3 CRT phosphor
    THEME_BLUE,
    THEME_MONO,
    THEME_LIGHT,
    THEME_COUNT
};

const Theme& theme(); // the active palette
ThemeId current_theme();
const char* theme_name(ThemeId id); // "Dark", "Green phosphor", ...
const char* theme_slug(ThemeId id); // "dark", "green-phosphor", ... (config)
ThemeId theme_from_slug(const std::string& slug); // unknown -> THEME_DARK

// Restyle the whole application from the active palette (QPalette + the
// regenerated stylesheet). Custom painters read theme() per paint, and
// the restyle triggers a global repaint, so everything follows.
void apply_theme(QApplication& app);

void set_theme(ThemeId id, QApplication& app);

} // namespace tmog_gui

#endif
