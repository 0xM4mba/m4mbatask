#ifndef EVILDOJO_TMOG_GUI_THEME_H
#define EVILDOJO_TMOG_GUI_THEME_H

#include <QColor>

class QApplication;

namespace tmog_gui {

// Palette roles shared by the custom-painted widgets. Dark-with-green-
// phosphor is the default; the full theme set (amber/blue/mono/light)
// arrives with the phase 4 theme engine checkbox.
struct Theme {
    QColor window, base, border, grid, text, muted, accent, accent_dim;
};

const Theme& theme();

void apply_dark_theme(QApplication& app);

} // namespace tmog_gui

#endif
