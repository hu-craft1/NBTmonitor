// SPDX-License-Identifier: GPL-3.0-only
// what one app shows on a Sport page; the page calls it under its lock
#ifndef PLATFORM_SPORT_PAGE_SCREEN_HPP
#define PLATFORM_SPORT_PAGE_SCREEN_HPP
#include "platform/sport-reader/sport-reader.h"
#include <stdint.h>

namespace sport_page {
enum { max_images = 60, max_feeds = 8, max_texts = 32, text_bytes = 80 };
// OPTION > Settings of a description has a menu of radio buttons for each thing that can be set
enum { settings_menus = 3, max_choices = 4 };
// of the buttons that confirm a restart of the head unit and the uninstall of the app
enum { restart_action = 952, uninstall_action = 1016 };
// the state of such a menu, and the first of its buttons' actions and tick models
struct Menu {
    unsigned state, action, tick;
};
inline Menu settings_menu(unsigned i) {
    const Menu menus[settings_menus] = {{903, 908, 911}, {930, 931, 935}, {980, 981, 985}};
    return menus[i];
}

// the words of a popup over whatever the head unit shows
struct Message {
    const char *title, *lines[2], *button;
};

struct Feed {
    const char* property;
    unsigned interval_ms, quiet_ms;
    bool log_text;
};

class Screen {
public:
    // the image models from first() on, at most max_images of them
    virtual unsigned first() const = 0;
    virtual unsigned count() const = 0;
    virtual void select(const SportData&, unsigned* ids) = 0;
    // the images of an empty page, which the description installs
    virtual void blank(unsigned* ids) = 0;
    // the turn, 0 to 3, in which a changed image is written: the lower the sooner
    virtual unsigned rank(unsigned, unsigned, unsigned) const { return 0; }
    virtual unsigned readings() const { return SPORT_ALL; }
    virtual const Feed* feed(unsigned) const { return 0; }
    virtual void deliver(unsigned, const char*, uint64_t) {}
    virtual void enter() {}
    // the toolbar flag was pressed while the page is shown
    virtual void flag() {}
    // the toolbar buttons under the flag, at most seven with the flag counted as one; pick() names them
    virtual unsigned pages() const { return 1; }
    virtual void pick(unsigned) {}
    // the title to show, for an app whose title changes; the same pointer while it stays
    virtual const char* title() const { return 0; }
    // text models the app writes besides its images: how many, which model each is and what it shows
    virtual unsigned texts() const { return 0; }
    virtual unsigned textModel(unsigned) const { return 0; }
    virtual const char* text(unsigned) const { return ""; }
    // one image model outside the range of first(), for a toolbar button whose icon changes
    virtual unsigned iconModel() const { return 0; }
    virtual unsigned icon() const { return 0; }
    // a line for the page's log after deliver(), zero for none
    virtual const char* report() { return 0; }
    // a short program in the app's folder that the page starts once per visit, after the first panel
    virtual const char* program() const { return 0; }
    // whether that program brings readings now; without any for a while it is started again
    virtual bool reads() const { return true; }
    // a program to start once more, asked once a beat after the first panel; 0 for most beats
    virtual const char* relaunch() { return 0; }
    virtual void speed(uint64_t, int, bool) {}
    virtual void expire(uint64_t) {}
    // milliseconds until the picture changes by itself, 0 when the next beat is soon enough
    virtual unsigned due_ms(uint64_t) const { return 0; }
    // whether what deliver() got last is to be drawn at once, asked once after it
    virtual bool urgent() { return false; }
    // a screen that times a run asks CDS for a steady speed more often
    virtual bool timing() const { return false; }
    // the radio buttons of a menu, none without that menu: choose() under the lock, store() outside it
    virtual unsigned choices(unsigned) const { return 0; }
    virtual unsigned choice(unsigned) const { return 0; }
    virtual void choose(unsigned, unsigned) {}
    virtual bool store(unsigned, unsigned) const { return true; }
    // OPTION > Settings > Reboot: restart() asks for it under the lock, then program() is started to send it
    virtual bool restartable() const { return false; }
    virtual void restart() {}
    // OPTION > Settings > Uninstall: the popup for a request that was saved, or not. none: no such button
    virtual const Message* uninstalling(bool /* marked */) const { return 0; }
    // a screen that watches the car also while its page is not shown: watch() is a step of that, under the lock.
    // running: the engine runs; start: its program is to be started. The popup to open now, none for most steps
    virtual bool watches() const { return false; }
    virtual const Message* watch(uint64_t, bool /* shown */, bool /* running */, bool& /* start */) { return 0; }

protected:
    ~Screen() {}
};

// copies the ids of a selected image set for the page
template<class Set> void copy(const Set& set, unsigned* ids) {
    for (unsigned i = 0; i < sizeof set.ids / sizeof set.ids[0]; ++i) ids[i] = set.ids[i];
}
}
#endif
