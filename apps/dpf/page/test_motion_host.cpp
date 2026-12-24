// SPDX-License-Identifier: GPL-3.0-only
// what moves on each page for the readings it has, beat by beat
#include "apps/dpf/page/dpf.hpp"
#include <assert.h>
#include <stdlib.h>

using namespace dpf_page;

struct Reading {
    unsigned metric;
    int value;
};

// the values of a visit that got these readings and no others
static Values got(Reading a, Reading b = Reading(), Reading c = Reading()) {
    const Reading all[] = {a, b, c};
    dpf::Sample samples[dpf::metric_count] = {};
    for (unsigned i = 0; i < 3; ++i) {
        if (i && !all[i].metric) continue;
        samples[all[i].metric].stamp_ms = 2000;
        samples[all[i].metric].value = all[i].value;
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const int fd = open("dpf-motion-record", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && !close(fd));
    Values v;
    v.read(1000, "dpf-motion-record");
    v.read(2100, "dpf-motion-record");
    return v;
}

static void filter() {
    const Reading flow = {dpf::pressure_diff, 6}, none = {dpf::pressure_diff, 0};
    const Reading hot = {dpf::filter_temp, 600}, asked = {dpf::regen_wanted, 1};
    for (unsigned beat = 0; beat < 9; ++beat) {
        assert(motion(got(flow), filter_page, monitor, beat) == dpf_soot + beat / 2 % 4);
        const Reading running = {dpf::regen_status, 3};
        assert(motion(got(flow, running), filter_page, monitor, beat) == dpf_burn + beat / 2 % 4);
    }
    assert(motion(got(none), filter_page, monitor, 1) == charges);
    assert(motion(got(flow), filter_page, statistics, 1) == charges);
    // bit 0 alone says that one runs; where the car has the state, nothing else is guessed
    const Reading idle = {dpf::regen_status, 2};
    assert(!regenerating(got(idle, hot, asked)) && regenerating(got(hot, asked)));
    const Reading warm = {dpf::filter_temp, 499}, unasked = {dpf::regen_wanted, 0};
    assert(!regenerating(got(warm, asked)) && !regenerating(got(hot, unasked)) && !regenerating(got(hot)));
}

static void turningParts() {
    const Reading off = {dpf::rpm, 0}, slow = {dpf::rpm, 800}, fast = {dpf::rpm, 2000};
    assert(motion(got(off), engine_page, monitor, 2) == charges);
    assert(motion(got(slow), engine_page, monitor, 2) == charges);
    assert(motion(got(slow), engine_page, monitor, 3) == engine_spin);
    assert(motion(got(slow), engine_page, monitor, 6) == engine_spin + 1);
    assert(motion(got(fast), engine_page, monitor, 2) == engine_spin);
    assert(motion(got(fast), engine_page, monitor, 6) == engine_spin + 2);
    assert(motion(got(fast), engine_page, monitor, 8) == charges);
    const Reading air = {dpf::air_mass, 200}, stopped = {dpf::air_mass, 0}, high = {dpf::turbo_speed, 112};
    assert(motion(got(stopped), turbo_page, monitor, 2) == charges);
    assert(motion(got(air), turbo_page, monitor, 3) == turbo_spin);
    assert(motion(got(air, high), turbo_page, monitor, 2) == turbo_spin);
}

static void stillPages() {
    const Reading fuel = {dpf::inj_quantity, 180};
    for (unsigned beat = 0; beat < 9; ++beat) assert(motion(got(fuel), injection_page, monitor, beat) == charges);
    const Reading charge = {dpf::battery_soc, 82};
    assert(motion(got(charge), battery_page, monitor, 3) == charges);
    for (unsigned page = 0; page < page_count; ++page)
        assert(motion(Values(), page, monitor, 1) == charges);
    const Reading flow = {dpf::pressure_diff, 6};
    const Models models(got(flow), filter_page, monitor, 3);
    assert(models.ids[moving - backdrop] == dpf_soot + 1);
}

int main() {
    char dir[] = "dpf-motion-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    filter();
    turningParts();
    stillPages();
    puts("DPF moving parts passed");
}
