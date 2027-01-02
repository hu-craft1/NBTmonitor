// SPDX-License-Identifier: GPL-3.0-only
// a popup of the page over whatever the head unit shows, closed by its button or after a while
#ifndef PLATFORM_IDRIVE_POPUP_HPP
#define PLATFORM_IDRIVE_POPUP_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/page_runtime.hpp"
#include "platform/idrive/text.hpp"

#ifndef POPUP_SHOWN_MS
#define POPUP_SHOWN_MS 20000
#define POPUP_SEEN_MS 3000   // up for less than this and not closed by the driver: nobody read it
#define POPUP_AGAIN_MS 5000  // after that it is asked for again
#define POPUP_WAIT_MS 60000  // or after this when it never came up
#endif

namespace page_runtime {
// every call comes on the page's own thread. a page that takes the screen takes a popup away and does not bring it
// back, so one that was not seen is asked for again
class Popup {
public:
    // ids in tools/build/first_start_notice.py
    enum { state = 970, event = 971, dismiss = 972, title_model = 973, button_model = 974, line_model = 976 };
    enum { lines = 2, repeats = 2 };

    explicit Popup(bmw::PluginApp& page) : page_(page), since_(0), again_ms_(0), left_(0), shown_(false) {
        bmw::FocusHandler focus = {this, onFocus}, button = {this, onDismiss};
        page.addHandler(state, 1, focus);
        page.addHandler(dismiss, button);
    }

    void open(const char* title, const char* const* text, const char* button) {
        write_text(page_, title_model, title);
        write_text(page_, button_model, button);
        for (unsigned i = 0; i < lines; ++i) write_text(page_, line_model + i, text[i]);
        left_ = repeats;
        ask(now_ms());
    }

    // closes itself some time after it came up, which iDrive may put off. true when it is asked for again
    bool step(uint64_t ms) {
        if (shown_ && ms - since_ >= uint64_t(POPUP_SHOWN_MS)) hide();
        if (!again_ms_ || ms < again_ms_ || !left_) return false;
        --left_;
        ask(ms);
        return true;
    }

private:
    static bool onFocus(void* context, const bmw::Parcel& parcel) {
        Popup& popup = *static_cast<Popup*>(context);
        bool shown = false;
        if (!parcel.readBool(shown)) return false;
        const uint64_t ms = now_ms();
        const bool missed = popup.shown_ && !shown && ms - popup.since_ < uint64_t(POPUP_SEEN_MS);
        if (shown || popup.shown_) popup.again_ms_ = missed ? ms + POPUP_AGAIN_MS : 0;
        popup.shown_ = shown;
        popup.since_ = ms;
        return true;
    }

    static bool onDismiss(void* context, const bmw::Parcel&) {
        static_cast<Popup*>(context)->hide();
        return true;
    }

    void ask(uint64_t ms) {
        again_ms_ = ms + POPUP_WAIT_MS;
        page_.triggerEvent(event);
    }

    // iDrive does not check that the popup is still open
    void hide() {
        const bool shown = shown_;
        shown_ = false;
        if (shown) page_.triggerEvent(event, bmw::Parcel(false));
    }

    bmw::PluginApp& page_;
    uint64_t since_, again_ms_;  // again_ms_: when to ask for it again, 0 once it was seen
    unsigned left_;  // how often it is still asked for again
    bool shown_;
};
}
#endif
