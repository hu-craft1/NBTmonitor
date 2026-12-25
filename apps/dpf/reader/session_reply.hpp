// SPDX-License-Identifier: GPL-3.0-only
// what a reply does to the session: the event it leaves, the reading it publishes and the identifier to ask next
#ifndef APPS_DPF_READER_SESSION_REPLY_HPP
#define APPS_DPF_READER_SESSION_REPLY_HPP
#include "apps/dpf/reader/session.hpp"

namespace dpf_reader {
inline void Session::finish(long long now_ms, const char* skipped) {
    received_ = true;
    reply_ms_ = now_ms;
    event_.nrc = sample_.nrc;
    event_.elapsed_ms = now_ms - started_ms_;
    if (skipped) {
        skip_ = true;
        event_.error = skipped;
        return;
    }
    if (waking_ || surveying_ || clearing_ || listing_) {
        event_.size = sample_.size;
        memcpy(event_.data, sample_.data, sizeof event_.data);
        return;
    }
    event_.raw = sample_.raw;
    event_.bytes = spec().width;
    event_.value = sample_.value;
    event_.choice = choice_.index(table_->at[metric_], metric_) + 1;
}

// no usable answer: the reading is left out, with the frame it got. several engine values in a row end the
// session; the other units rest instead
inline void Session::skip(long long now_ms, const char* error, const uint8_t* frame, size_t size) {
    if (!frame) sample_ = Reading();
    event_.size = frame ? unsigned(size) : 0;
    if (frame) memcpy(event_.data, frame, size < kDataBytes ? size : size_t(kDataBytes));
    finish(now_ms, error);
    if (waking_ || surveying_ || clearing_) return;
    if (metric_ < dpf::metric_other) {
        if (++errors_ >= kMaxErrors) fail(kExchange, error);
    } else if (metric_ == dpf::cabin_light) {
        lamp_.unanswered(now_ms);
    } else if (Rest* unit = resting(metric_)) {
        unit->unanswered(now_ms);
    }
}

inline void Session::receive(const uint8_t* p, size_t size, long long now_ms) {
    if (!check(now_ms)) return;
    // the tunnel has no transaction ID, so a second or a late answer is never taken for another read
    if (phase_ != kReading || received_ || late(spec().did, p, size)) return;
    const Result result = decode(spec(), p, size, sample_);
    if (result == kPending) {
        deadline_ms_ = started_ms_ + kPendingMs;
        return;
    }
    if (result == kRefused || result == kBad) {
        skip(now_ms, result == kRefused ? "hu-nrc" : "bad-reply", p, size);
        return;
    }
    const bool own = !waking_ && !surveying_ && !clearing_ && !listing_;
    // the log keeps these replies whole, so that the table or the layout of a block can be corrected
    if (result == kShape || (own && metric_ >= dpf::metric_other)) {
        event_.size = unsigned(size);
        memcpy(event_.data, p, size < kDataBytes ? size : size_t(kDataBytes));
    }
    if (own) {
        const bool value = metric_ < dpf::metric_other;
        if (value) errors_ = 0;
        else if (metric_ == dpf::cabin_light) lamp_.answered();
        else if (Rest* unit = resting(metric_)) unit->answered();
        if (result == kValue && value) {
            answered_ = true;
            if (dpf::locked_metrics & dpf::bit(metric_)) {
                rounds_ = 0;
                open_ = true;
            }
        }
        if (result != kDenied) {
            choice_.answer(table_->at[metric_], metric_);
        } else if (choice_.refuse(table_->at[metric_], metric_)) {
            retry_ = true;  // not this identifier: ask for the same value with the next one
        } else {
            refused_ |= dpf::bit(metric_);  // none is left
            if (!again_ms_) again_ms_ = now_ms + kAgainMs;
        }
    }
    const char* left = result == kRange ? "out-of-range" : result == kShape ? "width" : NULL;
    finish(now_ms, result == kDenied ? "denied" : left);
}

// a value, a wheel's pressure under the wheel the unit named, or the fault codes. an unusable answer keeps the
// last reading until it is too old
inline void Session::store(Samples& out) {
    if (skip_ && (errors_ || metric_ >= dpf::metric_other)) return;
    if (spec().width == kClutchBytes) return store_clutches(out, metric_, sample_, reply_ms_);
    dpf::Sample& sample = out.at[sample_.slot < dpf::metric_count ? sample_.slot : metric_];
    sample = dpf::Sample();
    if (skip_) return;
    sample.stamp_ms = (uint64_t)reply_ms_;
    sample.value = sample_.value;
    if (metric_ != dpf::fault_count) return;
    out.faults = sample_.faults;
    out.faults.stamp_ms = sample.stamp_ms;
}

inline bool Session::take(Samples& out, long long now_ms) {
    if (!check(now_ms) || phase_ != kReading || sending_ || !received_) return false;
    const bool step = waking_, extra = surveying_, cleared = clearing_;
    waking_ = surveying_ = clearing_ = false;
    turn_ = !step && !extra;
    phase_ = kReady;
    due_ms_ = now_ms + (errors_ ? int(kBackoffMs) : int(kGapMs)) + 1;
    if (cleared) {  // the codes are read again at once, whatever the unit said
        refused_ &= ~dpf::bit(dpf::fault_count);
        out.at[dpf::fault_count] = dpf::Sample();
        out.faults = dpf::Faults();
        metric_ = dpf::fault_count;
        slow_ms_ = 0;
        return true;
    }
    if (listing_) {
        listed(out, now_ms);
        return !drop_;
    }
    if (extra) {
        if (!drop_) ++survey_;
    } else if (step) {
        if (!drop_ && ++step_ == kWakes) {
            again();
            list_.reset();
        }
    } else {
        if (!drop_) {
            store(out);
            derive(*table_, out, cylinders_);
        }
        // the fault codes and the gearbox's adaptation change slowly: they wait before they are asked again
        const bool clutches = metric_ == dpf::rapid_a && out.at[dpf::fill_a].stamp_ms;
        if (metric_ == dpf::fault_count || clutches) slow_ms_ = now_ms + kFaultsMs;
    }
    if (!step && !extra && !lamp_.done(metric_, now_ms) && !retry_) metric_ = (metric_ + 1) % dpf::metric_count;
    if (!extra) retry_ = false;
    return !drop_;
}
}
#endif
