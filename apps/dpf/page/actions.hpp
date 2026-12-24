// SPDX-License-Identifier: GPL-3.0-only
// the fault codes' button: it turns into a bin, the bin asks, and a press after the question clears the codes
#ifndef APPS_DPF_PAGE_ACTIONS_HPP
#define APPS_DPF_PAGE_ACTIONS_HPP
#include "apps/dpf/page/codes.hpp"
#include "apps/dpf/page/ids.hpp"
#include "apps/dpf/page/values.hpp"

namespace dpf_page {
// guard_ms: a press this soon after the question does not count, so that quick presses clear nothing
enum { confirm_ms = 8000, guard_ms = 2000, clearing_ms = 10000 };

class Actions {
public:
    Actions() : dialog_(no_dialog), until_ms_(0), sent_ms_(0), pressed_(false), armed_(false) {}

    unsigned dialog() const { return dialog_; }
    bool armed() const { return armed_; }  // the button shows the bin
    void press() {
        if (dialog_ == clearing_codes) return;
        if (armed_) pressed_ = true;
        armed_ = true;
    }
    void cancel() {
        dialog_ = no_dialog;
        pressed_ = armed_ = false;
    }

    // a press made since the last call takes effect, and a dialog lapses when its time or its purpose is over
    void step(uint64_t ms, const dpf::Faults& faults, const char* request = RAM3_DPF_CLEAR) {
        const bool cleared = dialog_ == clearing_codes && faults.stamp_ms > sent_ms_;
        if (dialog_ != no_dialog && (cleared || ms >= until_ms_)) cancel();
        if (!pressed_) return;
        pressed_ = false;
        if (dialog_ == confirm_clear) {
            if (ms + confirm_ms < until_ms_ + guard_ms) return;
            write_clear(ms, request);
            sent_ms_ = ms;
            show(clearing_codes, ms + clearing_ms);
            armed_ = false;
        } else if (dialog_ == no_dialog) {
            if (faults.stamp_ms && faults.count) show(confirm_clear, ms + confirm_ms);
            else armed_ = false;  // nothing to clear
        }
    }

private:
    void show(unsigned dialog, uint64_t until_ms) {
        dialog_ = dialog;
        until_ms_ = until_ms;
    }
    unsigned dialog_;
    uint64_t until_ms_, sent_ms_;
    bool pressed_, armed_;
};
}
#endif
