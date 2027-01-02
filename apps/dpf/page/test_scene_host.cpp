// SPDX-License-Identifier: GPL-3.0-only
// the welcome page's scene: the pictures of the pressures and of the car's parts, and how the parts swing
#include "apps/dpf/page/opening.hpp"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

using namespace dpf_page;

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

static unsigned shown(const unsigned* ids, unsigned model) { return ids[model - backdrop]; }
static unsigned box(const unsigned* ids, unsigned at) { return shown(ids, corr_cells + at); }

// each wheel's picture follows its pressure, at its own corner whatever is open
static void pressures() {
    assert(tyre_picture(wheels(0, 24, 24, 24), 0) == 0 && tyre_picture(wheels(9, 24, 24, 24), 0) == 1);
    assert(tyre_picture(wheels(24, 24, 24, 24), 0) == 28 + 6 && tyre_picture(wheels(17, 24, 24, 24), 0) == 2 + 7);
    assert(tyre_picture(wheels(26, 26, 22, 26), 2) == 2 + 12);
    assert(tyre_picture(wheels(40, 40, 40, 40), 3) == 28 + 22 && tyre_picture(wheels(41, 24, 24, 24), 0) == 51);
    unsigned ids[64];
    Scene scene;
    for (unsigned open = 0; open < 2; ++open) {
        welcome_images(ids, wheels(24, 25, 26, 27), scene);
        assert(box(ids, near_front_box) == tyre_pictures + 34u && box(ids, far_front_box) == tyre_pictures + 135u);
        assert(shown(ids, moving) == tyre_pictures + 236u && shown(ids, picture) == tyre_pictures + 337u);
        scene.doors = 15;
        scene.hood = scene.boot = true;
    }
}

// each part that opens has its own model; the far doors share one picture
static void openings() {
    const Values v = wheels(24, 25, 26, 27);
    unsigned ids[64];
    Scene scene;
    welcome_images(ids, v, scene);
    assert(shown(ids, photo) == no_filter && shown(ids, load) == car_rear_left + 0u);
    assert(shown(ids, percent) == car_bonnet + 0u && shown(ids, percent + 1) == car_front_left + 0u);
    assert(shown(ids, percent + 2) == big_digits + 11u && ids[0] == welcome_backdrop + 0u);
    assert(box(ids, far_doors_box) == corr_blank && box(ids, boot_box) == corr_blank);
    scene.cabin = true;  // the interior light alone lights the cabin, the closed doors under it
    welcome_images(ids, v, scene);
    assert(shown(ids, photo) == car_cabin + 0u && shown(ids, load) == car_rear_left + 1u);
    assert(shown(ids, percent + 1) == car_front_left + 1u);
    scene.cabin = false;
    scene.doors = 1 | 8;  // an open door lights it too
    welcome_images(ids, v, scene);
    assert(shown(ids, photo) == car_cabin + 0u && shown(ids, load) == car_rear_left + 1u);
    assert(shown(ids, percent + 1) == car_front_left + 4u && box(ids, far_doors_box) == car_far_doors + 2u);
    scene.doors = 15;
    scene.hood = scene.boot = scene.lights = true;
    welcome_images(ids, v, scene);
    assert(shown(ids, load) == car_rear_left + 4u && shown(ids, percent) == car_bonnet + 3u);
    assert(box(ids, far_doors_box) == car_far_doors + 14u && box(ids, boot_box) == car_boot + 3u);
    assert(ids[0] == welcome_backdrop + 1u);
    scene.lights = false;
    welcome_images(ids, v, scene);
    assert(box(ids, boot_box) == car_boot + 2u);
    // the left indicators take the mirror of an open driver's door with them, the right ones do not
    scene.turns = 1;
    welcome_images(ids, v, scene);
    assert(shown(ids, percent + 2) == car_indicators + 3u);
    scene.turns = 3;
    welcome_images(ids, v, scene);
    assert(shown(ids, percent + 2) == car_indicators + 4u);
    scene.turns = 2;
    welcome_images(ids, v, scene);
    assert(shown(ids, percent + 2) == car_indicators + 1u);
    scene.doors = 0;
    scene.turns = 3;
    welcome_images(ids, v, scene);
    assert(shown(ids, percent + 2) == car_indicators + 2u);
}

// a part swings a step each beat towards what the car says; the first scene and a still page show it at once
static void swings() {
    Opening opening;
    Scene open;
    open.doors = 1;
    opening.move(open, false);
    assert(open.swung(front_left_door) == swing_steps && !open.swung(bonnet_lid));
    for (int step = swing_steps - 1; step >= 0; --step) {
        Scene shut;
        opening.move(shut, false);
        assert(shut.swung(front_left_door) == unsigned(step));
    }
    for (unsigned step = 1; step <= swing_steps + 1; ++step) {
        Scene raised;
        raised.hood = true;
        opening.move(raised, false);
        assert(raised.swung(bonnet_lid) == (step < swing_steps ? step : unsigned(swing_steps)));
    }
    Scene still;
    opening.move(still, true);
    assert(!still.swung(bonnet_lid));
    opening.rest();
    Scene back;
    back.boot = true;
    opening.move(back, false);
    assert(back.swung(boot_lid) == swing_steps);
}

// a wheel that lost its reading keeps the last pressure however long, until a new one takes its place
static void kept() {
    dpf::Sample last[dpf::metric_count];
    memset(last, 0, sizeof last);
    Values first = wheels(24, 25, 0, 27), none = wheels(0, 0, 0, 0), next = wheels(19, 0, 0, 0), old;
    first.recall(last, 2100, 1000);
    none.recall(last, 900000, 800000);
    assert(tyre_picture(none, 0) == tyre_picture(first, 0) && tyre_picture(none, 1) == tyre_picture(first, 1));
    assert(!tyre_picture(none, 2));
    assert(!none.link() && first.link());
    last[dpf::coolant].stamp_ms = 2000;
    old.recall(last, 2000 + old_ms, 0);  // the page comes up long after: the tyres stay, the coolant's figure does not
    assert(old.has(dpf::tyre_fl) && !old.has(dpf::coolant));
    next.recall(last, 900000, 800000);
    assert(next.value(dpf::tyre_fl) == 19 && next.value(dpf::tyre_fr) == 25 && tyre_picture(next, 0) == 2 + 9);
}

int main() {
    char dir[] = "dpf-scene-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    pressures();
    openings();
    swings();
    kept();
    puts("DPF pressures and car pictures passed");
}
