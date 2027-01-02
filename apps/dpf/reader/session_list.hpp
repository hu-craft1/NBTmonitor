// SPDX-License-Identifier: GPL-3.0-only
// the list's turn: it counts as one value of the round, under the first of the values it reads
#ifndef APPS_DPF_READER_SESSION_LIST_HPP
#define APPS_DPF_READER_SESSION_LIST_HPP
#include "apps/dpf/reader/session.hpp"

namespace dpf_reader {
// the values asked next in turn: those read one by one and, for the whole list, the first of its values
inline dpf::mask_t Session::round(dpf::mask_t asked) {
    const dpf::mask_t taken = list_.takes(*table_, asked);
    return (asked & ~refused_ & ~taken) | (taken & (~taken + 1));
}

// the list's requests follow each other closely, so the values move with the engine
inline void Session::listed(Samples& out, long long now_ms) {
    const bool whole = list_.reading();
    listing_ = false;
    turn_ = whole;  // the survey does not come between the values being added
    if (!skip_) errors_ = 0;
    due_ms_ = now_ms + (errors_ ? int(kBackoffMs) : int(kListGapMs)) + 1;
    if (skip_ && !strcmp(event_.error, "denied")) {
        list_.refused(*table_, event_.nrc);
    } else if (skip_) {
        list_.lost();
    } else if (!whole) {
        list_.answered();
    } else if (list_.store(*table_, sample_, reply_ms_, out)) {
        answered_ = true;
        for (unsigned i = 0; i < dpf::metric_engine; ++i)
            if (out.at[i].stamp_ms == uint64_t(reply_ms_) && (dpf::locked_metrics & dpf::bit(i))) {
                open_ = true;
                rounds_ = 0;
            }
        derive(*table_, out, cylinders_);
    }
    if (list_.shaken() && !again_ms_) again_ms_ = now_ms + kAgainMs;  // also when every value still answers
    if (whole) metric_ = (metric_ + 1) % dpf::fuel_flow;
}
}
#endif
