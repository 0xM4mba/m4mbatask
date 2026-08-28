#include "gui/app_settings.h"

namespace tmog_gui {

tmog::Settings& app_settings() {
    static tmog::Settings s;
    static bool loaded = false;
    if (!loaded) {
        tmog::load_settings(s, tmog::settings_path()); // absent file is fine
        loaded = true;
    }
    return s;
}

void save_app_settings() {
    tmog::save_settings(app_settings(), tmog::settings_path());
}

} // namespace tmog_gui
