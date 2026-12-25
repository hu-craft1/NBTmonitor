// SPDX-License-Identifier: GPL-3.0-only
// what one app shows on a Sport page; the page calls it under its lock
#ifndef PLATFORM_SPORT_PAGE_SCREEN_HPP
#define PLATFORM_SPORT_PAGE_SCREEN_HPP
#include "platform/sport-reader/sport-reader.h"
#include <stdint.h>

namespace sport_page {
enum { max_images = 60, max_feeds = 8, max_texts = 32, text_bytes = 80 };
// OPTION > Settings of a description: its radio buttons come two to a state, the states counted from
// settings_state on, and each button has an action and a tick model
enum { settings_state = 920, settings_action = 930, settings_tick = 934, max_boxes = 4 };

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
    // whether this model is written before the others: what covers most of the page
    virtual bool early(unsigned) const { return false; }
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
    virtual void speed(uint64_t, int, bool) {}
    virtual void expire(uint64_t) {}
    // milliseconds until the picture changes by itself, 0 when the next beat is soon enough
    virtual unsigned due_ms(uint64_t) const { return 0; }
    // whether what deliver() got last is to be drawn at once, asked once after it
    virtual bool urgent() { return false; }
    // a screen that times a run asks CDS for a steady speed more often
    virtual bool timing() const { return false; }
    // the radio buttons of OPTION > Settings, none without that menu. setting() is all they show, as one number:
    // choose() under the lock, store() outside it
    virtual unsigned boxes() const { return 0; }
    virtual unsigned setting() const { return 0; }
    virtual bool ticked(unsigned, unsigned) const { return false; }  // of a setting and a box
    virtual unsigned pressed(unsigned setting, unsigned) const { return setting; }  // what a press asks for
    virtual void choose(unsigned) {}
    virtual bool store(unsigned) const { return true; }

protected:
    ~Screen() {}
};

// copies the ids of a selected image set for the page
template<class Set> void copy(const Set& set, unsigned* ids) {
    for (unsigned i = 0; i < sizeof set.ids / sizeof set.ids[0]; ++i) ids[i] = set.ids[i];
}
}
#endif
