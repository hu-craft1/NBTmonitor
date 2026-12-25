// SPDX-License-Identifier: GPL-3.0-only
// units beside the engine's: each rests when unanswered, and a gearbox reply fills five readings
#ifndef APPS_DPF_READER_REST_HPP
#define APPS_DPF_READER_REST_HPP
#include "apps/dpf/reader/samples.hpp"

namespace dpf_reader {
// a car without the unit, or a unit that stays silent, does not slow the other values down
class Rest {
public:
    Rest() : pause_ms_(0), errors_(0) {}

    // the wanted metrics, without the unit's while it rests
    dpf::mask_t rested(dpf::mask_t mask, dpf::mask_t unit, long long now_ms) const {
        return now_ms < pause_ms_ ? mask & ~unit : mask;
    }
    void answered() { errors_ = 0; }
    void unanswered(long long now_ms) {
        if (++errors_ < kTyreTries) return;
        errors_ = 0;
        pause_ms_ = now_ms + kTyrePauseMs;
    }

private:
    long long pause_ms_;
    unsigned errors_;
};

// first is the reading of clutch A, the other four follow it
inline void store_clutches(Samples& out, unsigned first, const Reading& reading, long long reply_ms) {
    for (unsigned i = 0; i < 5; ++i) {
        out.at[first + i].stamp_ms = (uint64_t)reply_ms;
        out.at[first + i].value = reading.clutch[i];
    }
}

// six when the page asks for cylinder 5, as only one set to six does; kept while the quantity is not asked
inline unsigned cylinders(dpf::mask_t mask, unsigned last) {
    if (!(mask & dpf::bit(dpf::inj_quantity))) return last;
    return mask & dpf::bit(dpf::corr_5) ? 6 : 4;
}

// the fuel flow in tenths of a litre an hour from the speed and the injected quantity of one cylinder in tenths
// of a milligram: each cylinder every second turn, and 835 grams of diesel to the litre
inline void derive(const Table& table, Samples& out, unsigned cylinders) {
    const dpf::Sample &speed = out.at[dpf::rpm], &quantity = out.at[dpf::inj_quantity];
    if (table.at[dpf::fuel_flow].did || !speed.stamp_ms || !quantity.stamp_ms) return;
    const long long tenths = (long long)speed.value * (quantity.value > 0 ? quantity.value : 0);
    out.at[dpf::fuel_flow].stamp_ms = quantity.stamp_ms;
    out.at[dpf::fuel_flow].value = int((tenths * 30 * cylinders + 417500) / 835000);
}
}
#endif
