// SPDX-License-Identifier: GPL-3.0-only
// what the engine, turbo, injection and battery pages put in the cards, the centre and the pictures
#ifndef APPS_DPF_PAGE_PAGES_HPP
#define APPS_DPF_PAGE_PAGES_HPP
#include "apps/dpf/page/cards.hpp"
#include "apps/dpf/page/values.hpp"

namespace dpf_page {
struct Shown {
    unsigned metric, decimals;
};

// the card of a metric on each page, in the order of the cards
// the four pages from the engine to the battery
static const Shown page_cards[4][6] = {
    {{dpf::coolant, 0}, {dpf::fuel_temp, 0}, {dpf::rpm, 0},
     {dpf::oil_pressure, 1}, {dpf::oil_target, 1}, {dpf::oil_level, 0}},
    {{dpf::boost_target, 2}, {dpf::turbo_speed, 0}, {dpf::air_mass, 0},
     {dpf::intake_temp, 0}, {dpf::charge_temp, 0}, {dpf::ambient, 0}},
    {{dpf::inj_quantity, 1}, {dpf::fuel_flow, 1}, {dpf::rail, 0},
     {dpf::fuel_temp, 0}, {dpf::avg_consumption, 1}, {dpf::rail_target, 0}},
    {{dpf::voltage, 1}, {dpf::battery_temp, 0}, {dpf::current, 0},
     {dpf::alternator, 0}, {dpf::voltage_dde, 1}, {dpf::outside_temp, 0}}};

// boost pressures are shown above the ambient one, in hundredths of a bar
inline Number number(const Values& v, const Shown& s) {
    Number n = {v.value(s.metric), s.decimals, s.metric == dpf::current};
    if (s.metric != dpf::boost && s.metric != dpf::boost_target) return n;
    const int above = n.value - (v.has(dpf::ambient) ? v.value(dpf::ambient) : int(standard_hpa));
    n.value = above > 0 ? (above + 5) / 10 : 0;
    return n;
}

// the image of a cylinder's correction in hundredths of a milligram
inline unsigned correction(int hundredths) {
    if (hundredths < -corr_limit) return corr_below;
    if (hundredths > corr_limit) return corr_above;
    return corr_values + (hundredths + corr_limit + corr_step / 2) / corr_step;
}

// ids is indexed by slot - backdrop
inline void page_values(unsigned* ids, const Values& v, unsigned page, unsigned cylinders = 4) {
    for (unsigned i = 0; i < 6; ++i) {
        const Shown& s = page_cards[page - engine_page][i];
        digits(ids + cards[i].slot - backdrop, cards[i], number(v, s), v.has(s.metric));
    }
    static const Shown middle[4] = {
        {dpf::oil_temp, 0}, {dpf::boost, 2}, {dpf::metric_count, 0}, {dpf::battery_soc, 0}};
    const Shown& m = middle[page - engine_page];
    if (m.metric != dpf::metric_count) digits(ids + percent - backdrop, centre, number(v, m), v.has(m.metric));
    if (page == injection_page)
        for (unsigned i = 0; i < cylinders; ++i) {
            const unsigned metric = dpf::corr_1 + i, box = (corr_boxes - cylinders) / 2 + i;
            ids[corr_cells - backdrop + box] = v.has(metric) ? correction(v.value(metric)) : unsigned(corr_dash);
        }
    if (page == battery_page && v.has(dpf::battery_soc)) {
        const int soc = v.value(dpf::battery_soc);
        const int level = soc < 0 ? 0 : soc > 100 ? 100 : soc;
        ids[moving - backdrop] = charges + (level * charge_steps + 50) / 100;
    }
}
}
#endif
