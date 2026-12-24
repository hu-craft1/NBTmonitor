// SPDX-License-Identifier: GPL-3.0-only
// what moves on each page: the image of the layer above the pictures for one beat of the page's refresh
#ifndef APPS_DPF_PAGE_MOTION_HPP
#define APPS_DPF_PAGE_MOTION_HPP
#include "apps/dpf/page/ids.hpp"
#include "apps/dpf/page/values.hpp"

namespace dpf_page {
inline bool regenerating(const Values& v) {
    using namespace dpf;
    if (v.has(regen_status)) return (v.value(regen_status) & 1) != 0;
    // a car without that status: the control unit asks for a regeneration and the filter is hot
    return v.has(regen_wanted) && v.value(regen_wanted) != 0 && v.has(filter_temp) &&
           v.value(filter_temp) >= int(hot_filter_c);
}

// still without any reading and while the value that shows the part at work reads zero
inline bool runs(const Values& v, unsigned metric) { return v.link() && (!v.has(metric) || v.value(metric) > 0); }

// a rotating part shows its further phases one every two beats, or every three while it turns slowly
inline unsigned turning(unsigned first, unsigned beat, bool fast) {
    const unsigned phase = (beat / (fast ? 2 : 3)) % spin_phases;
    return phase ? first + phase - 1 : unsigned(charges);
}

// the first image of the charges is empty: nothing moves. the battery's filling is put there by its page
inline unsigned motion(const Values& v, unsigned page, unsigned tab, unsigned beat) {
    using namespace dpf;
    const unsigned still = charges;
    if (page == filter_page) {
        if (tab != monitor) return still;
        if (regenerating(v)) return dpf_burn + (beat / 2) % burn_frames;
        return runs(v, pressure_diff) ? dpf_soot + (beat / 2) % soot_frames : still;
    }
    if (page == engine_page)
        return runs(v, rpm) ? turning(engine_spin, beat, v.value(rpm) >= int(fast_rpm)) : still;
    if (page == turbo_page)
        return runs(v, air_mass) ? turning(turbo_spin, beat, v.value(turbo_speed) >= int(fast_krpm)) : still;
    return still;
}
}
#endif
