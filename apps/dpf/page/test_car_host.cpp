// SPDX-License-Identifier: GPL-3.0-only
// the welcome page's car: what the vehicle data says is lit and open, and the pictures at its wheels
#include "apps/dpf/page/car.hpp"
#include "apps/dpf/page/scene.hpp"
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>

using namespace dpf_page;

static void car() {
    Car seen;
    assert(!seen.lights() && !seen.doors() && !seen.report());
    seen.deliver(Car::lamps, "{\"lights\":{\"brights\":0,\"parking\":1,\"frontFog\":0,\"rearFog\":0}}");
    assert(seen.lights() && strstr(seen.report(), "parking") && !seen.report());
    seen.deliver(Car::lamps, "{\"lights\":{\"brights\":0,\"parking\":0}}");
    assert(!seen.lights());
    // 2 is a door the car does not have
    seen.deliver(Car::doors_feed, "{\"doors\":{\"driver\":0,\"passenger\":1,\"driverRear\":2,\"passengerRear\":1}}");
    assert(seen.doors() == 10);
    seen.deliver(Car::doors_feed, 0);
    assert(seen.doors() == 10);
    seen.deliver(Car::trunk, "{\"trunk\":1}");
    seen.deliver(Car::lid, "{\"lid\":1}");
    assert(seen.boot() && seen.hood());
    seen.deliver(Car::lid, "{\"lid\":0}");
    assert(seen.boot() && !seen.hood());
}

// the car reports only the switch: the flashing is timed from that moment
static void switched() {
    Car seen;
    assert(!seen.due_ms(500) && !seen.changed());
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 1000);
    assert(seen.changed() && !seen.changed());
    // half a flash after the word, then dark and lit in turn
    assert(seen.turns() == 3 && !seen.lit(1000) && !seen.lit(1349) && seen.lit(1350) == 3 && !seen.lit(1700));
    assert(seen.lit(2050) == 3 && seen.due_ms(1000) == 350 && seen.due_ms(1340) == 10 && seen.due_ms(1600) == 100);
    // the same word again, as the answer to a question, moves nothing
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 1900);
    assert(!seen.changed() && !seen.lit(1900) && seen.lit(2100) == 3);
    seen.deliver(Car::indicator, "{\"turnSignal\":0}", 5000);
    assert(seen.changed() && !seen.turns() && seen.lit(5000) == 3 && !seen.lit(5350) && !seen.due_ms(5350));
    seen.deliver(Car::indicator, "{\"turnSignal\":1}", 9000);
    assert(!seen.lit(9000) && seen.lit(9350) == 1);
    // a text that stays the same does not use up the log, so a later change still reaches it
    seen.report();
    for (unsigned i = 0; i < 100; ++i) seen.deliver(Car::indicator, "{\"turnSignal\":1}", 9100 + i);
    seen.deliver(Car::indicator, "{\"turnSignal\":2}", 9500);
    assert(seen.turns() == 2 && strstr(seen.report(), "turnSignal\":2"));
}

// the car reports every flash: the picture runs from its "on" to its "off", both half a flash later
static void reported() {
    Car seen;
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 1000);
    seen.deliver(Car::indicator, "{\"turnSignal\":0}", 1400);
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 1800);
    assert(!seen.lit(1800) && seen.lit(2150) == 3 && seen.lit(2600) == 3 && seen.due_ms(2150) == 700);
    seen.deliver(Car::indicator, "{\"turnSignal\":0}", 2260);
    assert(seen.lit(2609) == 3 && !seen.lit(2610) && !seen.due_ms(2610));
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 2650);
    assert(!seen.lit(2650) && seen.lit(3000) == 3);
}

// readings of the four wheels, in tenths of a bar
static Values wheels(int fl, int fr, int rl, int rr) {
    const int tenths[4] = {fl, fr, rl, rr};
    dpf::Sample samples[dpf::metric_count];
    memset(samples, 0, sizeof samples);
    for (unsigned i = 0; i < 4; ++i) {
        samples[dpf::tyre_fl + i].stamp_ms = tenths[i] ? 2000 : 0;
        samples[dpf::tyre_fl + i].value = tenths[i];
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const char* path = "dpf-test-record";
    FILE* file = fopen(path, "w");
    assert(size > 0 && file && fwrite(line, 1, size, file) == size_t(size) && !fclose(file));
    Values values;
    values.read(1000, path);
    values.read(2100, path);
    assert(!remove(path));
    return values;
}

// each wheel's picture follows its pressure; anything open takes the pressures away, not the colours
static void pressures() {
    assert(tyre_picture(wheels(0, 24, 24, 24), 0) == 0 && tyre_picture(wheels(9, 24, 24, 24), 0) == 1);
    assert(tyre_picture(wheels(24, 24, 24, 24), 0) == 28 + 6 && tyre_picture(wheels(17, 24, 24, 24), 0) == 2 + 7);
    assert(tyre_picture(wheels(26, 26, 22, 26), 2) == 2 + 12);
    assert(tyre_picture(wheels(40, 40, 40, 40), 3) == 28 + 22 && tyre_picture(wheels(41, 24, 24, 24), 0) == 51);
    unsigned ids[64];
    Scene scene;
    welcome_images(ids, wheels(24, 25, 26, 27), scene);
    assert(ids[moving - backdrop] == tyre_pictures + 34u && ids[photo - backdrop] == tyre_pictures + 337u);
    // all four tyres green; then the front left low, the rear right over the range and no reading at the rear left
    assert(ids[percent - backdrop] == tyre_colours + 1u && ids[percent + 1 - backdrop] == tyre_colours + 7u);
    assert(ids[percent + 2 - backdrop] == tyre_colours + 12u + 4u);
    welcome_images(ids, wheels(17, 41, 0, 45), scene);
    assert(ids[percent - backdrop] == tyre_colours + 0u && ids[percent + 1 - backdrop] == tyre_colours + 8u);
    assert(ids[percent + 2 - backdrop] == tyre_colours + 12u + 8u);
    // the left indicators are with the rear left wheel, the right ones with the rear right
    Scene turning;
    turning.turns = 1;
    welcome_images(ids, wheels(24, 25, 26, 27), turning);
    assert(ids[percent - backdrop] == tyre_colours + 4u && ids[percent + 1 - backdrop] == tyre_colours + 7u);
    turning.turns = 3;
    turning.doors = 1;
    welcome_images(ids, wheels(24, 25, 26, 27), turning);
    assert(ids[percent - backdrop] == cabin_colours + 4u && ids[percent + 1 - backdrop] == tyre_colours + 10u);
    scene.doors = 12;
    scene.hood = true;
    welcome_images(ids, wheels(24, 25, 26, 27), scene);
    assert(ids[moving - backdrop] == car_parts + 2u && ids[picture - backdrop] == car_parts + 5u);
    assert(ids[load - backdrop] == car_parts + 6u && ids[photo - backdrop] == car_parts + 9u);
    // the tyres keep their colour while something is open
    assert(ids[percent - backdrop] == cabin_colours + 1u && ids[percent + 2 - backdrop] == tyre_colours + 16u);
    scene.doors = 0;
    scene.hood = false;
    scene.boot = scene.cabin = true;  // the interior light alone lights the cabin too
    welcome_images(ids, wheels(24, 25, 26, 27), scene);
    assert(ids[moving - backdrop] == car_parts + 0u && ids[load - backdrop] == car_parts + 7u);
    assert(ids[photo - backdrop] == car_parts + 10u && ids[0] == welcome_backdrop + 0u);
    assert(ids[percent - backdrop] == cabin_colours + 1u);
}

// a wheel that lost its reading keeps the last pressure however long, until a new one takes its place
static void kept() {
    dpf::Sample last[dpf::metric_count];
    memset(last, 0, sizeof last);
    Values first = wheels(24, 25, 0, 27), none = wheels(0, 0, 0, 0), next = wheels(19, 0, 0, 0);
    first.recall(last, 2100, 1000);
    none.recall(last, 900000, 800000);
    assert(tyre_state(none, 0) == 1 && tyre_picture(none, 1) == tyre_picture(first, 1) && !tyre_state(none, 2));
    assert(!none.link() && first.link());
    next.recall(last, 900000, 800000);
    assert(next.value(dpf::tyre_fl) == 19 && next.value(dpf::tyre_fr) == 25 && tyre_state(next, 0) == 2);
}

int main() {
    char dir[] = "dpf-car-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    car();
    switched();
    reported();
    pressures();
    kept();
    puts("DPF car and pressures passed");
}
