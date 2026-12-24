// SPDX-License-Identifier: GPL-3.0-only
// the cabin light's turns: read about once a second between the others, and left to rest when unanswered
#ifndef APPS_DPF_READER_LAMP_HPP
#define APPS_DPF_READER_LAMP_HPP
#include "apps/dpf/reader/samples.hpp"

namespace dpf_reader {
class Lamp {
public:
    Lamp() : due_ms_(0), pause_ms_(0), resume_(0), errors_(0), ahead_(false) {}

    // the wanted metrics, without the light while it rests
    dpf::mask_t rested(dpf::mask_t mask, long long now_ms) const {
        return now_ms < pause_ms_ ? mask & ~dpf::bit(dpf::cabin_light) : mask;
    }
    // points metric at the value to ask next: the light ahead of its turn once it is old, else the next wanted one
    void pick(dpf::mask_t mask, unsigned& metric, long long now_ms, bool values) {
        ahead_ = values && due_ms_ && now_ms >= due_ms_ && metric != dpf::cabin_light &&
                 (mask & dpf::bit(dpf::cabin_light));
        if (ahead_) {
            resume_ = metric;
            metric = dpf::cabin_light;
        }
        while (!(mask & dpf::bit(metric))) metric = (metric + 1) % dpf::metric_count;
    }
    // a value's request is over: true when the light went ahead, and the others go on where they were
    bool done(unsigned& metric, long long now_ms) {
        if (metric != dpf::cabin_light) return false;
        due_ms_ = now_ms + kLampMs;
        if (!ahead_) return false;
        ahead_ = false;
        metric = resume_;
        return true;
    }
    void answered() { errors_ = 0; }
    void unanswered(long long now_ms) {
        if (++errors_ < kTyreTries) return;
        errors_ = 0;
        pause_ms_ = now_ms + kTyrePauseMs;
    }

private:
    long long due_ms_, pause_ms_;  // due_ms_: zero until the light was asked in its turn
    unsigned resume_, errors_;
    bool ahead_;
};
}
#endif
