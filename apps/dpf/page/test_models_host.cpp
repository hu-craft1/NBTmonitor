// SPDX-License-Identifier: GPL-3.0-only
// the installed images chosen for both tabs, their blank state and the flag that switches the tab
#include "apps/dpf/page/dpf.hpp"
#include <assert.h>
#include <stdlib.h>

using namespace dpf_page;

static unsigned id(const unsigned* ids, unsigned slot) { return ids[slot - backdrop]; }

// the figures of the design: soot 28.4 g, ash 0.7 g, 143 km, 245 degrees, 6 mbar, 521 km and the statistics
static Values design(const int* override_value = 0, unsigned override_metric = 0) {
    const int figures[dpf::metric_count] = {284, 7, 143, 245, 6, 521, 8, 0, 90, 154, 141, 284, 0, 0, 231};
    dpf::Sample samples[dpf::metric_count];
    for (unsigned i = 0; i < dpf::metric_count; ++i) {
        samples[i].stamp_ms = 2000;
        samples[i].value = override_value && i == override_metric ? *override_value : figures[i];
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const int fd = open("dpf-models-record", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && !close(fd));
    Values v;
    v.read(1000, "dpf-models-record");
    v.read(2100, "dpf-models-record");
    assert(v.link());
    return v;
}

static void monitorTab() {
    const unsigned d = monitor_digits, blank = d + 11, fraction = d + 22;
    const Models m(design(), filter_page, monitor);
    assert(id(m.ids, backdrop) == 55000 && id(m.ids, split_backdrop) == 55002);
    assert(id(m.ids, photo) == filter_image && id(m.ids, load) == soot_load + 6);
    assert(id(m.ids, percent) == big_digits + 3 && id(m.ids, percent+1) == big_digits + 6);
    assert(id(m.ids, percent+2) == big_digits + 11);
    const unsigned tens = padded(d + 2, button_glyphs), thousands = padded(blank, line_glyphs);  // the larger cells
    assert(id(m.ids, soot_cells) == d + 8 && id(m.ids, soot_cells+1) == tens && id(m.ids, soot_cells+2) == d + 16);
    assert(id(m.ids, ash_cells) == d && id(m.ids, ash_cells+1) == blank && id(m.ids, ash_cells+2) == d + 19);
    assert(id(m.ids, since_km_cells) == d + 3 && id(m.ids, since_km_cells+2) == d + 1);
    assert(id(m.ids, since_km_cells+3) == thousands && id(m.ids, filter_cells+2) == d + 2);
    assert(id(m.ids, pressure_cells) == d + 6 && id(m.ids, pressure_cells+1) == blank);
    assert(id(m.ids, interval_cells+2) == d + 5 && id(m.ids, interval_cells+3) == blank);
    assert(fraction == d + 22);
}

// its figures are texts: the tab's images are its backdrop and empty models
static void statisticsTab() {
    const Models m(design(), filter_page, statistics);
    assert(id(m.ids, backdrop) == 55001 && id(m.ids, split_backdrop) == 55003);
    assert(id(m.ids, photo) == no_filter && id(m.ids, load) == no_load && id(m.ids, percent) == big_digits + 11);
    assert(id(m.ids, soot_cells) == monitor_digits + 11 && id(m.ids, soot_cells+2) == monitor_digits + 22);
    assert(id(m.ids, picture) == pictures && id(m.ids, moving) == charges && id(m.ids, corr_cells) == corr_blank);
}

static void limits() {
    int below = -39;
    Models m(design(&below, dpf::pressure_diff), filter_page, monitor);
    assert(id(m.ids, pressure_cells) == monitor_digits + 9 && id(m.ids, pressure_cells+1) == monitor_digits + 3);
    assert(id(m.ids, pressure_cells+2) == monitor_digits + 10);
    int full = 900;
    m = Models(design(&full, dpf::soot), filter_page, monitor);
    assert(id(m.ids, load) == soot_load + load_steps && id(m.ids, percent) == big_digits);
    assert(id(m.ids, percent+1) == big_digits && id(m.ids, percent+2) == big_digits + 1);
}

// the installed state is the welcome page without any value: the shut car and a dash at each corner
static void blankAndButtons() {
    sport_page::Dpf screen;
    unsigned empty[64], ids[64];
    screen.blank(empty);
    assert(screen.first() == 32 && screen.count() == 35 && !screen.readings() && screen.program());
    assert(id(empty, backdrop) == welcome_backdrop && id(empty, split_backdrop) == welcome_split);
    assert(id(empty, moving) == tyre_pictures + 2*tyre_block && id(empty, picture) == tyre_pictures + 3*tyre_block);
    assert(id(empty, photo) == no_filter && id(empty, load) == car_rear_left);
    assert(id(empty, soot_cells) == monitor_digits + 11 && id(empty, soot_cells+2) == monitor_digits + 22);
    assert(id(empty, percent) == car_bonnet && id(empty, percent+1) == car_front_left);
    assert(id(empty, percent+2) == big_digits + 11);
    assert(id(empty, corr_cells) == tyre_pictures && id(empty, corr_cells+1) == tyre_pictures + tyre_block);
    assert(id(empty, corr_cells+far_doors_box) == corr_blank && id(empty, corr_cells+boot_box) == corr_blank);
    // a page left goes first, then the backdrops, then what shows something else, then what is new
    assert(screen.rank(picture - backdrop, tyre_pictures, pictures) == 0);
    assert(screen.rank(soot_cells - backdrop, monitor_digits + 3, monitor_digits + 11) == 0);
    assert(screen.rank(0, welcome_backdrop, monitor_backdrop) == 1);
    assert(screen.rank(split_backdrop - backdrop, welcome_split, split_monitor_backdrop) == 1);
    assert(screen.rank(photo - backdrop, car_cabin, filter_image) == 2);
    assert(screen.rank(soot_cells - backdrop, monitor_digits + 11, monitor_digits + 3) == 3);
    screen.select(SportData(), ids);
    assert(!memcmp(ids, empty, screen.count() * sizeof(unsigned)));
    screen.pick(filter_page);
    screen.select(SportData(), ids);
    assert(id(ids, backdrop) == monitor_backdrop && id(ids, soot_cells) == monitor_digits + 10);
    assert(id(ids, percent) == big_digits + 10 && id(ids, photo) == filter_image && id(ids, picture) == pictures);
    screen.pick(filter_page);
    screen.select(SportData(), ids);
    assert(id(ids, backdrop) == statistics_backdrop && id(ids, photo) == no_filter);
    screen.enter();
    screen.select(SportData(), ids);
    assert(id(ids, backdrop) == monitor_backdrop);
    screen.flag();
    screen.select(SportData(), ids);
    assert(!memcmp(ids, empty, screen.count() * sizeof(unsigned)));
}

// the welcome page lights the rear axle while xDrive is known to be off, both axles while it is on
static void drivenAxles() {
    for (unsigned shown = pill_none; shown <= pill_busy; ++shown) {
        Scene scene;
        scene.xdrive = shown;
        const Models made(Values(), welcome_page, monitor, 0, scene);
        const bool rear = shown == pill_on || shown == pill_off;
        assert(id(made.ids, corr_cells + rear_drive_box) == unsigned(rear ? car_drive_rear : corr_blank));
        assert(id(made.ids, corr_cells + front_drive_box) == unsigned(shown == pill_on ? car_drive_front : corr_blank));
    }
}

int main() {
    monitorTab();
    statisticsTab();
    limits();
    blankAndButtons();
    drivenAxles();
    unlink("dpf-models-record");
    puts("DPF models passed");
}
