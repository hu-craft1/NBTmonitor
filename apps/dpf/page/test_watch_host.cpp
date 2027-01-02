// SPDX-License-Identifier: GPL-3.0-only
// the watch for a regeneration: what the readings say of it, when it is told and when the car is looked at
#include "apps/dpf/page/alerts.hpp"
#include <assert.h>

using namespace dpf_page;

static const char path[] = "test-watch-record";
static const int unread = -1000;

// a record with the status, the requested regeneration and the filter's temperature taken at ms
static Values reading(uint64_t ms, int status, int wanted, int temp) {
    static Values values;
    values = Values();
    values.read(ms, "missing");
    dpf::Sample samples[dpf::metric_count];
    memset(samples, 0, sizeof samples);
    const unsigned metrics[] = {dpf::regen_status, dpf::regen_wanted, dpf::filter_temp};
    const int said[] = {status, wanted, temp};
    for (unsigned i = 0; i < 3; ++i) {
        if (said[i] == unread) continue;
        samples[metrics[i]].stamp_ms = ms;
        samples[metrics[i]].value = said[i];
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(fd >= 0 && write(fd, line, size) == size && !close(fd));
    values.read(ms, path);
    unlink(path);
    return values;
}

static void states() {
    assert(regen_of(reading(10, unread, unread, unread)) == regen_unread);
    assert(regen_of(reading(10, 1, unread, unread)) == regen_running);
    assert(regen_of(reading(10, 2, 1, 600)) == regen_idle);  // the status is believed where there is one
    assert(regen_of(reading(10, unread, 0, 650)) == regen_idle);
    assert(regen_of(reading(10, unread, 1, 300)) == regen_waiting);
    assert(regen_of(reading(10, unread, 1, unread)) == regen_waiting);
    assert(regen_of(reading(10, unread, 1, 600)) == regen_running);
}

// readings every 500 ms from a time on; how many of them told of a new regeneration
static unsigned feed(Watch& watch, uint64_t from, unsigned steps, int wanted, int temp) {
    unsigned told = 0;
    for (unsigned i = 0; i < steps; ++i) {
        const uint64_t ms = from + 500 * i;
        watch.step(ms, true);
        if (watch.began(reading(ms, unread, wanted, temp), ms)) ++told;
    }
    return told;
}

static void told() {
    Watch watch;
    assert(!feed(watch, 1000, 1, 1, 600));       // one reading is not enough
    assert(feed(watch, 1500, 100, 1, 600) == 1);  // and it is told once, however long it lasts
    assert(!feed(watch, 60000, 10, 1, 300) && !feed(watch, 70000, 10, 1, 600));  // a cooler stretch within it
    assert(!feed(watch, 80000, 10, 0, 600) && !feed(watch, 90000, 10, 1, 600));  // over for too short a while
    assert(!feed(watch, 100000, 1, 0, 200) && !feed(watch, 100000 + calm_ms, 1, 0, 200));
    assert(feed(watch, 200000, 10, 1, 600) == 1);
}

static void looks() {
    Watch watch;
    assert(watch.step(1000, true) && watch.looking());
    assert(!watch.silent(1000 + program_ms - 1) && watch.silent(1000 + program_ms));
    assert(!watch.silent(1000 + program_ms + 500));  // the reader is started once in a look
    assert(watch.step(1000 + look_ms - 1, true) && !watch.step(1000 + look_ms, true));
    assert(!watch.step(1000 + look_ms + rest_ms - 1, true) && watch.step(1000 + look_ms + rest_ms, true));
    // an idle filter ends the look at once, and a car that answers has its reader
    const uint64_t ms = 1000 + look_ms + rest_ms;
    assert(!watch.began(reading(ms, unread, 0, 200), ms) && !watch.looking() && !watch.silent(ms + program_ms));
}

static void engine() {
    Watch watch;
    assert(!watch.step(1000, false) && !watch.looking());
    assert(watch.step(2000, true) && !watch.step(2500, false) && !watch.looking());
    assert(feed(watch, 3000, 10, 1, 600) == 1);
    // a stop at the lights does not tell it again, a longer one does
    assert(!watch.step(10000, false) && !feed(watch, 40000, 10, 1, 600));
    assert(!watch.step(50000, false) && !watch.step(50000 + off_ms, false));
    assert(feed(watch, 60000 + off_ms, 10, 1, 600) == 1);
}

// how many of the unit's lists of five the values take
static unsigned lists(dpf::mask_t mask) {
    unsigned count = 0;
    for (; mask; mask &= mask - 1) ++count;
    return (count + 4) / 5;
}

static void beside() {
    const dpf::mask_t wanted = dpf::bit(dpf::regen_wanted), temp = dpf::bit(dpf::filter_temp);
    assert(!watch_beside(injection_page, reading(10, unread, 1, 600), 4));
    assert(watch_beside(engine_page, reading(10, unread, unread, unread), 4) == wanted);
    assert(watch_beside(engine_page, reading(10, unread, 0, unread), 4) == wanted);
    assert(watch_beside(turbo_page, reading(10, unread, 1, unread), 4) == (wanted | temp));
    // six cylinders: a regeneration is told beside the injection page too, in the three lists its values take
    assert(watch_beside(injection_page, reading(10, unread, unread, unread), 6) == wanted);
    assert(watch_beside(injection_page, reading(10, unread, 1, unread), 6) == (wanted | temp));
    const dpf::mask_t alone = wanted_metrics(injection_page, monitor, 6);
    assert(lists(alone) == 3 && lists(alone | wanted | temp) == 3);
    // the engine's, turbo's and battery's values stay within the unit's two lists of five with them
    const unsigned pages[] = {engine_page, turbo_page, battery_page};
    for (unsigned i = 0; i < 3; ++i) assert(lists(wanted_metrics(pages[i], monitor) | wanted | temp) <= 2);
}

// the reader stays until quick return is switched off, and then as long as the alert's looks need it
static void staying() {
    const char *ready = "dpf-test-ready", *alert = "dpf-test-alert", *filter = "dpf-test-filter";
    unlink(ready);
    unlink(alert);
    unlink(filter);
    assert(dpf::reader_stay(ready, alert, filter) == dpf::stay_ms);
    assert(save_switch(alert, false) && dpf::reader_stay(ready, alert, filter) == dpf::stay_ms);
    assert(save_switch(ready, false) && dpf::reader_stay(ready, alert, filter) == dpf::leave_ms);
    assert(save_switch(alert, true) && dpf::reader_stay(ready, alert, filter) == dpf::stay_ms);
    // a car without its filter has no looks
    assert(save_switch(filter, false) && dpf::reader_stay(ready, alert, filter) == dpf::leave_ms);
    assert(int(dpf::stay_ms) > int(look_ms) + int(rest_ms));
    unlink(ready);
    unlink(alert);
    unlink(filter);
}

int main() {
    states();
    told();
    looks();
    engine();
    beside();
    staying();
    puts("DPF regeneration watch checks passed");
}
