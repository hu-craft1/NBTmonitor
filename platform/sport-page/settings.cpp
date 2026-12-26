// SPDX-License-Identifier: GPL-3.0-only
// the Option menu's settings: a radio button for each choice of the screen, which keeps the chosen one
#include "platform/sport-page/page.hpp"

namespace sport_page {
void Page::configureSettings() {
    if (!screen_.choices()) return;
    const bmw::FocusHandler buttons[max_choices] = {{this, &Page::option<0>}, {this, &Page::option<1>}};
    for (unsigned i = 0; i < screen_.choices() && i < max_choices; ++i) addHandler(settings_action + i, buttons[i]);
    const bmw::FocusHandler opened = {this, settingsFocus};
    addHandler(settings_state, 1, opened);
}

// the radio buttons are checkboxes underneath: a press may untick the ticked one, so all are sent again
void Page::tickSettings() {
    pthread_mutex_lock(&lock_);
    const unsigned chosen = screen_.choice();
    pthread_mutex_unlock(&lock_);
    for (unsigned i = 0; i < screen_.choices() && i < max_choices; ++i) updateModel(settings_tick + i, i == chosen);
}

bool Page::settingsFocus(void* object, const bmw::Parcel& parcel) {
    bool active = false;
    if (!parcel.readBool(active)) return false;
    if (active) static_cast<Page*>(object)->tickSettings();
    return true;
}

bool Page::take(unsigned wanted) {
    pthread_mutex_lock(&lock_);
    const unsigned before = screen_.choice();
    const bool changed = !closing_ && wanted != before;
    if (changed) screen_.choose(wanted);
    pthread_mutex_unlock(&lock_);
    if (changed && !screen_.store(wanted)) {
        // back to the kept choice, so the radio buttons show what the next start will use
        note("setting not saved");
        pthread_mutex_lock(&lock_);
        if (screen_.choice() == wanted) screen_.choose(before);
        pthread_mutex_unlock(&lock_);
    }
    tickSettings();
    return true;
}
}
