// SPDX-License-Identifier: GPL-3.0-only
// the engine unit's lists of values under F302 and F303: filled one value a request, then read whole
#ifndef APPS_DPF_READER_LIST_HPP
#define APPS_DPF_READER_LIST_HPP
#include "apps/dpf/reader/samples.hpp"

namespace dpf_reader {
// five is what the car's unit took into one list; a page has at most ten values, so two lists can stay filled
enum { kPerList = 5, kLists = 2 };
enum { kRepeats = 3 };  // how often a value the unit says it does not have, or a longer list, is tried again

class List {
public:
    List() : asked_(0), rejected_(0), seen_(0), lacking_(0), group_(0), count_(0), cap_(kPerList), lists_(kLists),
             repeats_(0), tries_(), off_(false), passing_(false) { reset(); }

    // the engine unit's values that are read through a list; one it refuses there is asked by itself again
    dpf::mask_t covers(const Table& table) const {
        return off_ || !table.list ? 0 : dpf::value_metrics & ~rejected_ & ~table.alone;
    }
    // those of them the page asks
    dpf::mask_t takes(const Table& table, dpf::mask_t mask) const { return mask & covers(table) & table.readable(); }
    // whether the next request reads a list
    bool reading() const { return holds_[slot()] == int(group_) && filled_[slot()] == size(); }

    // a newly refused value does not count as another set
    void plan(dpf::mask_t wanted) {
        const bool other = ((wanted ^ asked_) & ~rejected_) != 0;
        asked_ = wanted;
        if (other) regroup();
    }
    // the session with the unit changed or a request got no usable answer: what the unit holds is not known
    void lost() { holds_[0] = holds_[1] = -1; }
    // whether a refusal may pass: its reason says so, or what it cut off was not tried often enough
    bool shaken() const { return passing_ || (rejected_ & ~lacking_) || (shortened() && repeats_ < kRepeats); }
    // whether to try everything again, with the values refused one by one too. one that a list took before, or
    // that tells a regeneration, is never given up
    bool doubtful(dpf::mask_t refused) const {
        const dpf::mask_t alert = dpf::bit(dpf::filter_temp) | dpf::bit(dpf::regen_wanted);
        return off_ || shaken() || (rejected_ & refused & (seen_ | alert));
    }
    // after the extended session was asked for or a refusal that may pass, everything is tried again
    void reset() {
        const bool counted = !off_ && !passing_;
        if (counted && shortened()) ++repeats_;
        suspect_ = dpf::metric_count;
        for (unsigned i = 0; i < dpf::metric_count; ++i) {
            tried_[i] = 0;
            if (counted && (rejected_ & dpf::bit(i)) && ++tries_[i] >= kRepeats) lacking_ |= dpf::bit(i);
        }
        cap_ = kPerList;
        lists_ = kLists;
        rejected_ = denied_ = full_ = filled_[0] = filled_[1] = 0;
        off_ = passing_ = false;
        regroup();
    }

    Spec spec(const Table& table) const {
        const bool fill = holds_[slot()] == int(group_) && !reading();
        Spec out = table.at[fill ? next() : unsigned(dpf::rpm)];
        out.spare[0] = out.spare[1] = 0;
        if (fill) {
            out.did = table.at[next()].choice(tried_[next()]) | (unsigned(kAdd) + slot()) << 16;
        } else {
            out.did = unsigned(reading() ? kListId : kEmptyList) + slot();
            out.width = reading() ? unsigned(kListBytes) : 0;
        }
        return out;
    }

    // a list was emptied or took a value
    void answered() {
        const unsigned at = slot();
        if (holds_[at] != int(group_)) {
            holds_[at] = int(group_);
            filled_[at] = 0;
            return;
        }
        seen_ |= dpf::bit(next());
        lacking_ &= ~dpf::bit(next());
        tries_[next()] = 0;
        if (filled_[at]++ || order_[group_ * cap_] != suspect_) return;
        cap_ = full_;  // the value refused further down is taken as a first one: the list was full
        suspect_ = dpf::metric_count;
        regroup();
    }

    void refused(const Table& table, unsigned nrc);

    // the reply of a whole list, the values in the order they were added. false when its length is another,
    // as of a unit that keeps only the value added last
    bool store(const Table& table, const Reading& reply, long long reply_ms, Samples& out) {
        unsigned need = 0;
        for (unsigned i = 0; i < size(); ++i) need += table.at[order_[group_ * cap_ + i]].width;
        if (reply.size != need) {
            if (slot()) lists_ = 1;
            else cap_ = 1;
            regroup();
            return false;
        }
        const uint8_t* at = reply.data;
        for (unsigned i = 0; i < size(); ++i) {
            const unsigned metric = order_[group_ * cap_ + i];
            const Spec& spec = table.at[metric];
            const int value = convert(spec, at);
            at += spec.width;
            out.at[metric] = dpf::Sample();
            if (value > spec.high) continue;
            out.at[metric].stamp_ms = (uint64_t)reply_ms;
            out.at[metric].value = value;
        }
        denied_ = 0;
        group_ = (group_ + 1) % groups();
        if (!group_ && !shortened()) repeats_ = 0;  // the whole page came at full length
        return true;
    }

private:
    // whether a refusal shortened the lists or took the second one away
    bool shortened() const { return cap_ < kPerList || lists_ < kLists; }
    // whether the value has a further identifier for a list. the charge has none: the reply of its other one is a block
    bool more(const Table& t, unsigned m) const { return m != dpf::battery_soc && tried_[m] + 1 < t.at[m].choices(); }
    unsigned slot() const { return group_ % lists_; }
    unsigned groups() const { return count_ ? (count_ + cap_ - 1) / cap_ : 1; }
    unsigned size() const { return count_ - group_ * cap_ < cap_ ? count_ - group_ * cap_ : cap_; }
    unsigned next() const { return order_[group_ * cap_ + filled_[slot()]]; }

    // the values in the order they are listed, a doubtful one first
    void regroup() {
        count_ = 0;
        if (suspect_ < dpf::metric_count) order_[count_++] = suspect_;
        const dpf::mask_t rest = asked_ & ~rejected_;
        for (unsigned i = 0; i < dpf::metric_count; ++i)
            if (i != suspect_ && (rest & dpf::bit(i))) order_[count_++] = i;
        group_ = 0;
        lost();
    }

    dpf::mask_t asked_, rejected_, seen_, lacking_;  // seen_: a list has taken it, lacking_: tried often enough
    unsigned group_, count_, cap_, lists_, repeats_, suspect_, full_, denied_, filled_[kLists];
    unsigned order_[dpf::metric_count];
    unsigned tried_[dpf::metric_count];  // the identifiers of a value that a list refused
    unsigned tries_[dpf::metric_count];  // how often a value left out was tried again since a list took it
    int holds_[kLists];  // the set of values each list was emptied for, -1 when that is not known
    bool off_, passing_;
};
}

#include "apps/dpf/reader/list_refused.hpp"
#endif
