// SPDX-License-Identifier: GPL-3.0-only
// the engine unit's lists of values under F302 and F303: filled one value a request, then read whole
#ifndef APPS_DPF_READER_LIST_HPP
#define APPS_DPF_READER_LIST_HPP
#include "apps/dpf/reader/samples.hpp"

namespace dpf_reader {
// five is what the car's unit took into one list; a page has at most ten values, so two lists can stay filled
enum { kPerList = 5, kLists = 2 };

class List {
public:
    List() : asked_(0), group_(0), count_(0) { reset(); }

    // the engine unit's values that are read through a list; one it refuses there is asked by itself again
    dpf::mask_t covers(const Table& table) const {
        return off_ || !table.list ? 0 : dpf::value_metrics & ~rejected_;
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
    // after the extended session was asked for, everything is tried again
    void reset() {
        rejected_ = 0;
        suspect_ = dpf::metric_count;
        cap_ = kPerList;
        lists_ = kLists;
        denied_ = full_ = filled_[0] = filled_[1] = 0;
        off_ = false;
        regroup();
    }

    Spec spec(const Table& table) const {
        const bool fill = holds_[slot()] == int(group_) && !reading();
        Spec out = table.at[fill ? next() : unsigned(dpf::rpm)];
        out.spare[0] = out.spare[1] = 0;
        if (fill) {
            out.did |= (unsigned(kAdd) + slot()) << 16;
        } else {
            const bool read = reading();
            out.did = unsigned(read ? kListId : kEmptyList) + slot();
            out.width = read ? unsigned(kListBytes) : 0;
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
        if (filled_[at]++ || order_[group_ * cap_] != suspect_) return;
        cap_ = full_;  // the value refused further down is taken as a first one: the list was full
        suspect_ = dpf::metric_count;
        regroup();
    }

    // the unit said no
    void refused(unsigned nrc) {
        const bool service = nrc == 0x11 || nrc == 0x12 || nrc == 0x7F;
        const bool fill = holds_[slot()] == int(group_) && !reading();
        if (slot() && (service || !fill || !filled_[slot()])) {
            lists_ = 1;  // there is no second list: the first one is filled again for every set of five
        } else if (reading()) {
            off_ = ++denied_ > 2;
            lost();
            return;
        } else if (service || !fill) {
            off_ = true;
        } else if (filled_[slot()]) {
            suspect_ = next();  // full, or a value it does not have: it is asked as a first one next
            full_ = filled_[slot()];
        } else {
            rejected_ |= dpf::bit(next());
            suspect_ = dpf::metric_count;
        }
        regroup();
    }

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
        return true;
    }

private:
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

    dpf::mask_t asked_, rejected_;
    unsigned group_, count_, suspect_, cap_, lists_, full_, denied_, filled_[kLists], order_[dpf::metric_count];
    int holds_[kLists];  // the set of values each list was emptied for, -1 when that is not known
    bool off_;
};
}
#endif
