// SPDX-License-Identifier: GPL-3.0-only
// the digits, pictures and images of the engine, turbo, injection and battery pages
#include "apps/dpf/page/dpf.hpp"
#include <assert.h>
#include <stdlib.h>

using namespace dpf_page;

static unsigned id(const Models& m, unsigned slot) { return m.ids[slot - backdrop]; }

// the values of one page as the reader publishes them; a metric left out is missing
static Values record(const int (*figures)[2], unsigned count) {
    dpf::Sample samples[dpf::metric_count];
    memset(samples, 0, sizeof samples);
    for (unsigned i = 0; i < count; ++i) {
        samples[figures[i][0]].stamp_ms = 2000;
        samples[figures[i][0]].value = figures[i][1];
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const int fd = open("dpf-cards-record", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && !close(fd));
    Values v;
    v.read(1000, "dpf-cards-record");
    v.read(2100, "dpf-cards-record");
    return v;
}

static void engine() {
    const int figures[][2] = {{dpf::coolant, 88}, {dpf::rpm, 1850}, {dpf::oil_pressure, 32},
                              {dpf::oil_temp, -7}, {dpf::fuel_temp, 100}};
    const Models m(record(figures, 5), engine_page, monitor);
    const unsigned d = monitor_digits;
    assert(id(m, backdrop) == page_backdrops && id(m, split_backdrop) == page_backdrops + 1);
    assert(id(m, picture) == pictures + 1 && id(m, photo) == no_filter && id(m, load) == no_load);
    assert(id(m, soot_cells + 2) == wide_digits + 8 && id(m, soot_cells) == d + 8 && id(m, soot_cells + 1) == d + 11);
    assert(id(m, ash_cells + 2) == wide_digits && id(m, ash_cells) == d && id(m, ash_cells + 1) == d + 1);
    assert(id(m, since_km_cells) == d && id(m, since_km_cells + 1) == d + 5 && id(m, since_km_cells + 3) == d + 1);
    assert(id(m, filter_cells) == d + 2 && id(m, filter_cells + 1) == points + 3 && id(m, filter_cells + 2) == d + 11);
    assert(id(m, pressure_cells) == d + 10 && id(m, interval_cells) == d + 10);
    assert(id(m, percent) == big_digits + 7 && id(m, percent + 1) == big_digits + 10);
}

static void turbo() {
    const int figures[][2] = {{dpf::boost, 2453}, {dpf::boost_target, 2503}, {dpf::ambient, 1003},
                              {dpf::turbo_speed, 112}};
    Models m(record(figures, 4), turbo_page, monitor);
    assert(id(m, soot_cells + 2) == wide_digits && id(m, soot_cells) == monitor_digits + 5);
    assert(id(m, soot_cells + 1) == points + 1);
    assert(id(m, ash_cells + 2) == wide_digits + 2 && id(m, ash_cells + 1) == monitor_digits + 1);
    assert(id(m, percent) == big_digits + 5 && id(m, percent + 1) == big_digits + 4);
    assert(id(m, percent + 2) == big_points + 1);
    // without the ambient pressure the standard one is taken; below it the boost shows zero
    const int vacuum[][2] = {{dpf::boost, 990}};
    m = Models(record(vacuum, 1), turbo_page, monitor);
    assert(id(m, percent) == big_digits && id(m, percent + 1) == big_digits);
    assert(id(m, percent + 2) == big_points);
}

static void injection() {
    const int figures[][2] = {{dpf::inj_quantity, 184}, {dpf::fuel_flow, 2000}, {dpf::corr_1, 35},
                              {dpf::corr_2, -80}, {dpf::corr_3, 401}};
    const Models m(record(figures, 5), injection_page, monitor);
    const unsigned d = monitor_digits;
    assert(id(m, soot_cells + 2) == d + 16 && id(m, soot_cells) == d + 8 && id(m, soot_cells + 1) == d + 1);
    assert(id(m, ash_cells + 2) == d + 21 && id(m, ash_cells) == d + 9 && id(m, ash_cells + 1) == d + 9);
    // four cylinders use the four boxes in the middle of the six
    assert(id(m, corr_cells) == corr_blank && id(m, corr_cells + 5) == corr_blank);
    assert(id(m, corr_cells + 1) == corr_values + 87 && id(m, corr_cells + 2) == corr_values + 64);
    assert(id(m, corr_cells + 3) == corr_above && id(m, corr_cells + 4) == corr_dash);
    assert(id(m, picture) == pictures + 3);
    assert(correction(-400) == corr_values && correction(400) == corr_values + corr_count - 1);
    assert(correction(-401) == corr_below && id(m, percent) == big_digits + 11);
}

static void six() {
    const int figures[][2] = {{dpf::corr_1, 35}, {dpf::corr_5, -80}, {dpf::corr_6, -401}};
    Scene scene;
    scene.cylinders = 6;
    const Models m(record(figures, 3), injection_page, monitor, 0, scene);
    assert(id(m, picture) == pictures + 3);
    assert(id(m, corr_cells) == corr_values + 87 && id(m, corr_cells + 4) == corr_values + 64);
    assert(id(m, corr_cells + 1) == corr_dash && id(m, corr_cells + 5) == corr_below);
    // the other pages stay as they are with six
    assert(id(Models(Values(), engine_page, monitor, 0, scene), corr_cells) == corr_blank);
    assert(id(Models(Values(), engine_page, monitor, 0, scene), picture) == pictures + 1);
}

static void battery() {
    const int figures[][2] = {{dpf::current, 6}, {dpf::battery_temp, -20}, {dpf::outside_temp, -3},
                              {dpf::battery_soc, 82}, {dpf::voltage, 144}};
    Models m(record(figures, 5), battery_page, monitor);
    const unsigned d = monitor_digits;
    assert(id(m, since_km_cells) == d + 6 && id(m, since_km_cells + 1) == plus_sign);
    assert(id(m, ash_cells + 2) == wide_digits && id(m, ash_cells) == d + 2 && id(m, ash_cells + 1) == d + 10);
    assert(id(m, interval_cells) == d + 3 && id(m, interval_cells + 1) == d + 10);
    assert(id(m, soot_cells + 2) == d + 16 && id(m, moving) == charges + 8 && id(m, picture) == pictures + 4);
    const int loose[][2] = {{dpf::current, -150}};
    m = Models(record(loose, 1), battery_page, monitor);
    assert(id(m, since_km_cells + 3) == d + 10 && id(m, since_km_cells + 2) == d + 1);
    assert(id(m, moving) == charges && id(m, percent) == big_digits + 10);
}

int main() {
    engine();
    turbo();
    injection();
    six();
    battery();
    unlink("dpf-cards-record");
    puts("DPF page cards passed");
}
