// SPDX-License-Identifier: GPL-3.0-only
// OPTION > Settings: the radio buttons of the screen, which says what each press changes and keeps it
#include "platform/sport-page/page.hpp"

namespace sport_page {
void Page::configureSettings() {
    if (!screen_.boxes()) return;
    const bmw::FocusHandler buttons[max_boxes] = {{this, &Page::option<0>}, {this, &Page::option<1>},
                                                  {this, &Page::option<2>}, {this, &Page::option<3>}};
    for (unsigned i = 0; i < screen_.boxes() && i < max_boxes; ++i) addHandler(settings_action + i, buttons[i]);
    const bmw::FocusHandler opened = {this, settingsFocus};
    for (unsigned i = 0; i < screen_.boxes() && i < max_boxes; i += 2) addHandler(settings_state + i / 2, 1, opened);
}

// the radio buttons are checkboxes underneath: a press may untick a ticked one, so all are sent again
void Page::tickSettings() {
    pthread_mutex_lock(&lock_);
    const unsigned kept = screen_.setting();
    pthread_mutex_unlock(&lock_);
    for (unsigned i = 0; i < screen_.boxes() && i < max_boxes; ++i)
        updateModel(settings_tick + i, screen_.ticked(kept, i));
}

bool Page::settingsFocus(void* object, const bmw::Parcel& parcel) {
    bool active = false;
    if (!parcel.readBool(active)) return false;
    if (active) static_cast<Page*>(object)->tickSettings();
    return true;
}

bool Page::take(unsigned box) {
    pthread_mutex_lock(&lock_);
    const unsigned before = screen_.setting(), wanted = screen_.pressed(before, box);
    const bool changed = !closing_ && wanted != before;
    if (changed) screen_.choose(wanted);
    pthread_mutex_unlock(&lock_);
    if (changed && !screen_.store(wanted)) {
        // back to what is kept, so the radio buttons show what the next start will use
        note("setting not saved");
        pthread_mutex_lock(&lock_);
        if (screen_.setting() == wanted) screen_.choose(before);
        pthread_mutex_unlock(&lock_);
    }
    tickSettings();
    return true;
}
}
