// SPDX-License-Identifier: GPL-3.0-only
// which request goes out next: a clearing, a wake step, a value of the survey or the page's next value
#ifndef APPS_DPF_READER_SESSION_QUEUE_HPP
#define APPS_DPF_READER_SESSION_QUEUE_HPP
#include "apps/dpf/reader/session.hpp"

namespace dpf_reader {
// until one of the filter's readings answers, the engine is asked for those six alone, whatever the page shows:
// the run of requests an F10 B47 is known to answer after. what other units are asked for stays
inline dpf::mask_t Session::narrow(dpf::mask_t wanted) {
    const dpf::mask_t six = table_->readable() & dpf::monitor_metrics, listed = list_.covers(*table_);
    // with the list, only a filter value that is read by itself can need the unit unlocked
    const dpf::mask_t alone = table_->list ? dpf::dpf_metrics & ~listed : dpf::value_metrics;
    unlocking_ = !open_ && !spent_ && six && (wanted & alone);
    return unlocking_ ? six | (wanted & (listed | dpf::tyre_metrics | dpf::bit(dpf::cabin_light))) : wanted;
}

inline bool Session::queue(dpf::mask_t mask, long long now_ms) {
    if (mask > dpf::all_metrics) fail(kLocal, "bad-demand");
    mask = tyres_.rested(mask, dpf::tyre_metrics, now_ms);
    mask = lamp_.rested(gears_.rested(mask, dpf::clutch_metrics, now_ms), now_ms);
    if (now_ms < slow_ms_) mask &= ~(dpf::bit(dpf::fault_count) | dpf::clutch_metrics);
    const dpf::mask_t wanted = mask & table_->readable();
    if (!check(now_ms) || phase_ != kReady || (!clear_ && (!wanted || now_ms < due_ms_))) return false;
    if (clear_) {
        clear_ = waking_ = surveying_ = unlocking_ = false;
        clearing_ = true;
        listing_ = false;
        start(now_ms);
        return true;
    }
    const dpf::mask_t asked = narrow(wanted);
    // a unit that was not ready may answer now. while unlocking, a slow round is not cut short
    if (again_ms_ && now_ms >= again_ms_ && !unlocking_) again();
    // the extended session is for an engine unit that refuses the filter's locked values, or has answered nothing
    const dpf::mask_t values = asked & dpf::value_metrics, locked = values & dpf::locked_metrics;
    if (step_ == kWakes && values && !((locked ? locked : values) & ~refused_)) {
        if (answered_ && !(asked & dpf::dpf_metrics)) return false;
        if (!wake(now_ms) && !(asked & ~refused_)) return false;  // between rounds the others are still read
    }
    if (step_ == kWakes && !(asked & ~refused_)) return false;
    waking_ = step_ < kWakes;
    surveying_ = !waking_ && surveyDue(asked);
    listing_ = false;
    mask = round(asked);
    if (!waking_) {
        if (!mask) return false;
        lamp_.pick(mask, metric_, now_ms, !surveying_);
        const dpf::mask_t taken = list_.takes(*table_, asked);
        listing_ = !surveying_ && (taken & dpf::bit(metric_));
        if (listing_) list_.plan(asked & list_.covers(*table_));
    }
    start(now_ms);
    return true;
}

// every value asked for is refused: the extended session at once, again after a pause, then only the values again
inline bool Session::wake(long long now_ms) {
    if (rounds_ && !pause_ms_) pause_ms_ = now_ms + kRetryMs;
    if (now_ms < pause_ms_) return false;
    pause_ms_ = 0;
    if (rounds_ < kRounds) {
        ++rounds_;
        step_ = 0;
        if (unlocking_) metric_ = 0;  // after the steps the filter's values come before the tyres
    } else {
        spent_ = true;  // from here on the page's own values
        again();
    }
    return true;
}

inline void Session::start(long long now_ms) {
    phase_ = kQueued;
    event_ = Event();
    event_.wake = waking_;
    event_.survey = surveying_;
    event_.clear = clearing_;
    event_.list = listing_;
    event_.last = surveying_ && survey_ + 1 == kSurveys;
    event_.metric = metric_;
    event_.id = spec().did;
    event_.name = table_->label(kind(event_.id) >= kAdd ? event_.id & 0xFFFF : event_.id);
    received_ = skip_ = false;
    deadline_ms_ = now_ms + kReplyMs;
}
}
#endif
