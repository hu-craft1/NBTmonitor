// SPDX-License-Identifier: GPL-3.0-only
// page demand and the lifetime of a single outstanding request
#ifndef APPS_DPF_READER_SESSION_HPP
#define APPS_DPF_READER_SESSION_HPP
#include "apps/dpf/reader/choice.hpp"
#include "apps/dpf/reader/lamp.hpp"
#include "apps/dpf/reader/list.hpp"
#include "apps/dpf/reader/rest.hpp"
#include "apps/dpf/reader/samples.hpp"
#include "apps/dpf/reader/survey.hpp"

namespace dpf_reader {
class Session {
public:
    explicit Session(const Table& table)
        : table_(&table), metric_(0), refused_(0), step_(kWakes), rounds_(0), errors_(0), choice_(), phase_(kReady),
          status_(kOk), received_(false), sending_(false), drop_(false), skip_(false), retry_(false),
          waking_(false), answered_(false), sample_(), reply_ms_(0), due_ms_(0), deadline_ms_(0), started_ms_(0),
          pause_ms_(0), again_ms_(0), slow_ms_(0), oil_due_(false), survey_(kSurveys), cylinders_(4), surveying_(false),
          turn_(false), open_(false), clear_(false), clearing_(false), unlocking_(false), spent_(false),
          listing_(false), tyres_(), gears_(), lamp_(), list_() {}

    // ask the values of survey.hpp too, between those of the page
    void survey(bool wanted) { survey_ = wanted ? 0 : unsigned(kSurveys); }
    // the driver confirmed it on the page: clear the fault codes, once, as the next request
    void askClear() { clear_ = true; }
    Status status() const { return status_; }
    unsigned metric() const { return metric_; }
    bool queued() const { return phase_ == kQueued; }
    const Event& event() const { return event_; }
    // the value being read, with the identifier asked for it now; other requests have no width
    Spec spec() const {
        Spec now = table_->at[metric_];
        if (listing_) return list_.spec(*table_);
        if (waking_ || surveying_ || clearing_) {
            now.did = clearing_ ? unsigned(kClearFaults) : waking_ ? kWake[step_] : kSurvey[survey_];
            now.width = now.spare[0] = now.spare[1] = 0;
        } else {
            now.did = now.choice(choice_.index(now, metric_));
        }
        return now;
    }

    void fail(Status status, const char* error) {
        if (status_ != kOk) return;
        event_.error = error;
        status_ = status;
    }

    bool check(long long now_ms) {
        if (now_ms < 0) fail(kLocal, "clock");
        if (phase_ != kReady && now_ms >= deadline_ms_ && (!received_ || sending_)) {
            if (phase_ == kReading && !sending_ && status_ == kOk)
                skip(now_ms, "timeout", NULL, 0);
            else
                fail(kExchange, sending_ ? "blocked-send" : "timeout");
        }
        return status_ == kOk;
    }

    // a clearing goes on when the page is left
    void restrictTo(dpf::mask_t mask) {
        const dpf::mask_t own = (unlocking_ ? dpf::value_metrics : 0) |
                                (listing_ ? dpf::value_metrics : dpf::bit(metric_));
        if (clearing_ || (waking_ || surveying_ ? mask != 0 : (mask & own) != 0)) return;
        if (queued()) phase_ = kReady;
        if (phase_ == kReading) drop_ = true;
    }

    bool queue(dpf::mask_t mask, long long now_ms);

    bool begin(dpf::mask_t mask, long long now_ms) {
        restrictTo(mask);
        if (!check(now_ms) || !queued()) return false;
        phase_ = kReading;
        started_ms_ = now_ms;
        sending_ = true;
        received_ = drop_ = skip_ = false;
        deadline_ms_ = now_ms + kReplyMs;
        return true;
    }

    void sent(bool success, long long now_ms) {
        if (!check(now_ms)) return;
        if (!sending_ || !success) fail(kLink, "send");
        sending_ = false;
    }

    void receive(const uint8_t* p, size_t size, long long now_ms);
    bool take(Samples& out, long long now_ms);

private:
    enum Phase { kReady, kQueued, kReading };
    dpf::mask_t narrow(dpf::mask_t wanted);
    void start(long long now_ms);
    dpf::mask_t round(dpf::mask_t asked);
    void listed(Samples& out, long long now_ms);
    void finish(long long now_ms, const char* skipped);
    void skip(long long now_ms, const char* error, const uint8_t* frame, size_t size);
    void store(Samples& out);
    bool wake(long long now_ms);
    // the unit of a metric that may rest, none for the engine's and the light's
    Rest* resting(unsigned metric) {
        if (dpf::tyre_metrics & dpf::bit(metric)) return &tyres_;
        return (dpf::gearbox_metrics & dpf::bit(metric)) ? &gears_ : NULL;
    }
    // every other read, once the locked values answer or are given up; a page without them needs any answer.
    // a page read through the list is not slowed by it
    bool surveyDue(dpf::mask_t asked) const {
        if (survey_ >= kSurveys || !turn_ || list_.takes(*table_, asked)) return false;
        return rounds_ >= kRounds || open_ || (answered_ && !(asked & dpf::locked_metrics));
    }
    void again() {
        if (list_.doubtful(refused_)) list_.reset();
        choice_.retry(refused_);
        refused_ = 0;
        pause_ms_ = again_ms_ = 0;
    }
    const Table* table_;
    unsigned metric_;
    dpf::mask_t refused_;
    unsigned step_, rounds_, errors_;  // step_: the next wake step, kWakes when none
    Choice choice_;
    Phase phase_;
    Status status_;
    bool received_, sending_, drop_, skip_, retry_, waking_, answered_;
    Reading sample_;
    Event event_;
    long long reply_ms_, due_ms_, deadline_ms_, started_ms_, pause_ms_, again_ms_;
    long long slow_ms_;  // until then the fault codes and the gearbox are not asked
    bool oil_due_;  // but for the gearbox's oil temperature, not read yet since the clutches
    unsigned survey_;  // the next value of the survey, kSurveys when there is none
    unsigned cylinders_;  // of the engine, as the page is set: for the fuel flow
    bool surveying_, turn_, open_;  // turn_: the last read was a value; open_: a locked value has answered
    bool clear_, clearing_;         // a clearing is asked for, or is the request that is out
    bool unlocking_, spent_;        // only the monitor's six are asked; three wake rounds brought nothing
    bool listing_;                  // the request that is out belongs to the unit's list
    Rest tyres_, gears_;            // the tyre pressure unit and the gearbox's
    Lamp lamp_;
    List list_;
};
}

#include "apps/dpf/reader/session_queue.hpp"
#include "apps/dpf/reader/session_reply.hpp"
#include "apps/dpf/reader/session_list.hpp"
#endif
