#ifndef EVILDOJO_TMOG_GUI_APP_SETTINGS_H
#define EVILDOJO_TMOG_GUI_APP_SETTINGS_H

#include "core/settings.h"

namespace tmog_gui {

// The app's persistent settings, loaded from tmog::settings_path() on
// first use. Mutate via the core accessors, then save_app_settings();
// callers save on every change so a crash never loses preferences.
tmog::Settings& app_settings();
void save_app_settings();

} // namespace tmog_gui

#endif
