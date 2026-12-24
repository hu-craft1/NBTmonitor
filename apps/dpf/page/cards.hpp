// SPDX-License-Identifier: GPL-3.0-only
// one number into the digit cells of a card: right to left, with its decimal point and sign
#ifndef APPS_DPF_PAGE_CARDS_HPP
#define APPS_DPF_PAGE_CARDS_HPP
#include "apps/dpf/page/ids.hpp"

namespace dpf_page {
// cells of one card: count integer cells from the ones up and, when wide, one more to their right
struct Cells {
    unsigned slot, count;
    bool wide;
};

// the six cards, the same places on every page: left column from the top, then the right one
static const Cells cards[6] = {{soot_cells, 2, true},       {ash_cells, 2, true},
                               {since_km_cells, 4, false},  {filter_cells, 3, false},
                               {pressure_cells, 3, false},  {interval_cells, 4, false}};
static const Cells centre = {percent, 3, false};

// a value in units of its last decimal: 144 with one decimal is 14.4
struct Number {
    int value;
    unsigned decimals;
    bool plus;  // a positive value shows its sign
};

// the image of each cell, ids[0] being the slot of the lowest model of the cells
inline void digits(unsigned* ids, const Cells& cells, const Number& n, bool valid) {
    const bool big = cells.slot == percent;
    const unsigned base = big ? unsigned(big_digits) : unsigned(monitor_digits);
    for (unsigned i = 0; i < cells.count; ++i) ids[i] = base + 11;
    if (cells.wide) ids[cells.count] = base + 22;
    if (!valid) {
        ids[0] = base + 10;
        return;
    }
    const unsigned places = cells.count + (cells.wide ? 1 : 0);
    int widest = 1;
    for (unsigned i = 1; i < places; ++i) widest *= 10;
    const bool sign = n.value < 0 || (n.plus && n.value > 0);
    int value = n.value;
    if (value > (sign ? widest - 1 : widest * 10 - 1)) value = sign ? widest - 1 : widest * 10 - 1;
    if (value < 1 - widest) value = 1 - widest;
    unsigned rest = value < 0 ? -value : value;
    for (unsigned p = 0; p < places; ++p) {
        const unsigned digit = rest % 10;
        rest /= 10;
        unsigned image = base + digit;
        if (cells.wide && p == 0) image = n.decimals == 1 ? base + 12 + digit : wide_digits + digit;
        else if (n.decimals && p == n.decimals && !(cells.wide && n.decimals == 1))
            image = (big ? big_points : points) + digit;
        ids[cells.wide ? (p ? p - 1 : cells.count) : p] = image;
        if (rest == 0 && p >= n.decimals) {
            const unsigned next = p + 1;
            if (sign && next < places) ids[cells.wide ? p : next] = value < 0 ? base + 10 : unsigned(plus_sign);
            return;
        }
    }
}
}
#endif
