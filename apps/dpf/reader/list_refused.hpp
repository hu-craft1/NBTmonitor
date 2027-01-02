// SPDX-License-Identifier: GPL-3.0-only
// what a refusal does to the lists: a value is left out, they get shorter, or they are given up
#ifndef APPS_DPF_READER_LIST_REFUSED_HPP
#define APPS_DPF_READER_LIST_REFUSED_HPP
#include "apps/dpf/reader/list.hpp"

namespace dpf_reader {
// the unit said no
inline void List::refused(const Table& table, unsigned nrc) {
    const bool service = nrc == 0x11 || nrc == 0x12 || nrc == 0x7F;
    const bool fill = holds_[slot()] == int(group_) && !reading();
    passing_ = passing_ || (!service && nrc != 0x31);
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
        if (more(table, next())) ++tried_[next()];
        else rejected_ |= dpf::bit(next());
        suspect_ = dpf::metric_count;
    }
    regroup();
}
}
#endif
