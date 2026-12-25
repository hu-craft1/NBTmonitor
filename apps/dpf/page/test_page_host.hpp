// SPDX-License-Identifier: GPL-3.0-only
// the shared page harness with the DPF screen
#ifndef APPS_DPF_PAGE_TEST_PAGE_HOST_HPP
#define APPS_DPF_PAGE_TEST_PAGE_HOST_HPP
#define DPF_SETTINGS "test-dpf-settings"
#include "platform/sport-page/test_hmi_host.hpp"
#include "apps/dpf/page/dpf.hpp"

TEST_SPORT_FILES("libDpf.so", "DPF");

inline void press(const bmw::FocusHandler& button) { assert(button.function(button.object, bmw::Parcel())); }

inline bool shows(unsigned backdrop, const char* title) {
    return bmw::models[dpf_page::backdrop] == backdrop && !strcmp(bmw::title, title);
}

// the button of a page is the action after the flag's: choices[0] is the filter's
inline void open(unsigned page) {
    press(bmw::choices[page - 1]);
    bmw::dispatch();
}
// where in the order of the writes since a mark a model was first written, -1 when it was not
inline int written(unsigned mark, unsigned model) {
    for (unsigned i = mark; i < bmw::ordered; ++i)
        if (bmw::order[i % 1024] == model) return int(i - mark);
    return -1;
}

// the image models in the order of the writes since a mark, the first of them
inline unsigned firstImage(unsigned mark) {
    for (unsigned i = mark; i < bmw::ordered; ++i) {
        const unsigned model = bmw::order[i % 1024];
        if (model >= dpf_page::backdrop && model <= dpf_page::last_slot) return model;
    }
    return 0;
}

// leaving a page: its words go first, then the new backdrop and picture, and the figures after them
inline void turns() {
    open(dpf_page::gearbox_page);
    unsigned mark = bmw::ordered;
    open(dpf_page::engine_page);
    assert(firstImage(mark) == dpf_page::backdrop);
    for (unsigned i = 0; i < 10; ++i) {
        const int cleared = written(mark, dpf_page::clutch_texts + i);
        assert(cleared >= 0 && cleared < written(mark, dpf_page::backdrop));
        assert(!bmw::labels[dpf_page::clutch_texts + i][0]);
    }
    mark = bmw::ordered;
    open(dpf_page::faults_page);
    assert(firstImage(mark) == dpf_page::backdrop);
    const int picture = written(mark, dpf_page::picture), figure = written(mark, dpf_page::soot_cells);
    assert(picture >= 0 && figure >= 0 && picture < figure);
}

// the submenu of one setting opens: all its radio buttons are sent
static void submenu(unsigned i) { assert(bmw::settings[i].function(bmw::settings[i].object, bmw::Parcel(true))); }

// Animations > Off: the turbo stands still, and On turns it again
static void animations() {
    open(dpf_page::turbo_page);
    submenu(1);
    assert(bmw::ticks[2] == 1 && bmw::ticks[3] == 0);
    press(bmw::options[3]);
    assert(bmw::ticks[2] == 0 && bmw::ticks[3] == 1 && bmw::ticks[0] == 1 && bmw::ticks[1] == 0);
    assert(dpf_page::load_settings(DPF_SETTINGS) == dpf_page::no_animations);
    for (unsigned beat = 0; beat < 12; ++beat) {
        bmw::dispatch();
        assert(bmw::models[dpf_page::moving] == dpf_page::charges);
    }
    press(bmw::options[2]);
    assert(bmw::ticks[2] == 1 && bmw::ticks[3] == 0 && dpf_page::load_settings(DPF_SETTINGS) == 0);
}

// Injection > 6 cylinders are ticked, kept and drawn, and 4 again
static void settings() {
    animations();
    open(dpf_page::injection_page);
    assert(bmw::models[dpf_page::picture] == dpf_page::pictures + 3);
    submenu(0);
    assert(bmw::ticks[0] == 1 && bmw::ticks[1] == 0);
    press(bmw::options[1]);
    assert(bmw::ticks[0] == 0 && bmw::ticks[1] == 1 && bmw::ticks[2] == 1);
    assert(dpf_page::load_settings(DPF_SETTINGS) == dpf_page::six_cylinders);
    bmw::dispatch();
    assert(bmw::models[dpf_page::picture] == dpf_page::pictures_six);
    assert(bmw::models[dpf_page::corr_cells] == dpf_page::corr_dash);
    // pressing the ticked one unticks it on screen, so it is sent again
    bmw::ticks[1] = 0;
    press(bmw::options[1]);
    assert(bmw::ticks[1] == 1);
    press(bmw::options[0]);
    bmw::dispatch();
    assert(bmw::models[dpf_page::picture] == dpf_page::pictures + 3 && bmw::ticks[0] == 1);
    assert(bmw::models[dpf_page::corr_cells] == dpf_page::corr_blank);
    assert(dpf_page::load_settings(DPF_SETTINGS) == 0);
}
#endif
