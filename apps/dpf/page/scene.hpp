// SPDX-License-Identifier: GPL-3.0-only
// what a page shows besides the reader's numbers: the car of the welcome page and the state of a regeneration
#ifndef APPS_DPF_PAGE_SCENE_HPP
#define APPS_DPF_PAGE_SCENE_HPP
#include "apps/dpf/page/motion.hpp"

namespace dpf_page {
struct Scene {
    unsigned doors;  // open doors: bit 0 front left, 1 front right, 2 rear left, 3 rear right
    bool lights, hood, boot;  // hood and boot: the bonnet and the trunk are open
    bool cabin;               // the body unit says the interior light is on
    unsigned turns;           // indicators lit in this beat: bit 0 left, bit 1 right
    unsigned dialog;
    unsigned cylinders;  // of the engine, as the driver set it
    Scene() : doors(0), lights(false), hood(false), boot(false), cabin(false), turns(0), dialog(no_dialog),
              cylinders(4) {}
};

// tenths of a bar: low under 1.8 bar, or 0.4 bar and more under the highest wheel
inline bool low_tyre(const Values& v, unsigned wheel) {
    const unsigned metric = dpf::tyre_fl + wheel;
    if (!v.has(metric)) return false;
    int highest = 0;
    for (unsigned i = dpf::tyre_fl; i <= unsigned(dpf::tyre_rr); ++i)
        if (v.has(i) && v.value(i) > highest) highest = v.value(i);
    return v.value(metric) < 18 || v.value(metric) + 4 <= highest;
}

// the pictures of a wheel: none, under 1.0 bar, low ones from 1.0 to 3.5, others from 1.8 to 4.0, over 4.0
inline unsigned tyre_picture(const Values& v, unsigned wheel) {
    const unsigned metric = dpf::tyre_fl + wheel;
    if (!v.has(metric)) return 0;
    const int tenths = v.value(metric);
    if (tenths < 10) return 1;
    if (tenths <= 35 && low_tyre(v, wheel)) return 2 + tenths - 10;
    return tenths <= 40 ? 28 + tenths - 18 : 51;
}

// the colour of a wheel's tyre: 0 without a reading, 1 green, 2 red where its pressure is shown in red
inline unsigned tyre_state(const Values& v, unsigned wheel) {
    const unsigned shown = tyre_picture(v, wheel);
    if (!shown) return 0;
    return shown >= 28 && shown < 51 ? 1 : 2;
}

// the three models of the big digits show the tyres here, those of the rear wheels their side's indicators,
// and the left one the cabin's light, on when the unit says so or a door is open
inline void tyre_images(unsigned* ids, const Values& v, const Scene& scene) {
    unsigned state[4];
    for (unsigned wheel = 0; wheel < 4; ++wheel) state[wheel] = tyre_state(v, wheel);
    const unsigned rear_left = scene.cabin || scene.doors ? cabin_colours : tyre_colours;
    ids[percent - backdrop] = rear_left + state[2] + 3 * (scene.turns & 1);
    ids[percent + 1 - backdrop] = tyre_colours + 6 + state[3] + 3 * ((scene.turns >> 1) & 1);
    ids[percent + 2 - backdrop] = tyre_colours + 12 + 3*state[0] + state[1];
}

// what the model of a wheel shows while something is open: its door, the bonnet by the front left, the trunk
// by the rear left, and the badge of the closed bonnet by the front left
inline unsigned open_picture(const Scene& scene, unsigned wheel) {
    const unsigned door = (scene.doors >> wheel) & 1;
    if (wheel == 0) return car_parts + (scene.hood ? 2 : 0) + door;
    if (wheel == 1) return car_parts + (door ? 4 : 5);
    if (wheel == 2 && scene.boot) return car_parts + (door ? 8 : 7);
    return car_parts + (door ? (wheel == 2 ? 6 : 9) : 10);
}

// the pressures leave the picture while anything is open, the tyres keep their colour
inline void welcome_images(unsigned* ids, const Values& v, const Scene& scene) {
    static const unsigned slots[4] = {moving, picture, load, photo};
    const bool shut = !scene.doors && !scene.hood && !scene.boot;
    for (unsigned wheel = 0; wheel < 4; ++wheel)
        ids[slots[wheel] - backdrop] =
            shut ? tyre_pictures + tyre_block*wheel + tyre_picture(v, wheel) : open_picture(scene, wheel);
    tyre_images(ids, v, scene);
    ids[0] = welcome_backdrop + (scene.lights ? 1 : 0);
    ids[split_backdrop - backdrop] = welcome_split;
}

// the pill under the soot load, nothing without a word from the control unit
inline unsigned regen_pill(const Values& v) {
    if (v.has(dpf::regen_locked) && v.value(dpf::regen_locked)) return regen_pills + 2;
    if (regenerating(v)) return regen_pills + 1;
    return v.has(dpf::regen_status) || v.has(dpf::regen_wanted) ? unsigned(regen_pills) : unsigned(pictures);
}
}
#endif
