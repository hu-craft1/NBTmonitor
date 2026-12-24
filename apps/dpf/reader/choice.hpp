// SPDX-License-Identifier: GPL-3.0-only
// which identifier of each value is asked: the first answer of the control unit tells the family of this car
#ifndef APPS_DPF_READER_CHOICE_HPP
#define APPS_DPF_READER_CHOICE_HPP
#include "apps/dpf/reader/table.hpp"

namespace dpf_reader {
class Choice {
public:
    Choice() : tried_(), pick_(), settled_(0), family_(0) {}

    // the position among the identifiers of a value that is asked now: the car's family, then the others in turn
    unsigned index(const Spec& spec, unsigned metric) const {
        const unsigned count = spec.choices();
        if (!count) return 0;
        return (settled_ & dpf::bit(metric)) ? pick_[metric] : (family_ + tried_[metric]) % count;
    }

    // the unit refused it: true when another identifier of the value is left to ask
    bool refuse(const Spec& spec, unsigned metric) {
        if ((settled_ & dpf::bit(metric)) || tried_[metric] + 1 >= spec.choices()) return false;
        ++tried_[metric];
        return true;
    }

    // the unit answered it: the value keeps this identifier and the values not yet answered start from the same one
    void answer(const Spec& spec, unsigned metric) {
        pick_[metric] = index(spec, metric);
        settled_ |= dpf::bit(metric);
        if (spec.choices() > 1) family_ = pick_[metric];
    }

    // values that were given up are asked again, under each of their identifiers
    void retry(dpf::mask_t mask) {
        for (unsigned i = 0; i < dpf::metric_count; ++i)
            if (mask & dpf::bit(i)) tried_[i] = 0;
    }

private:
    unsigned tried_[dpf::metric_count], pick_[dpf::metric_count];
    dpf::mask_t settled_;
    unsigned family_;
};
}
#endif
