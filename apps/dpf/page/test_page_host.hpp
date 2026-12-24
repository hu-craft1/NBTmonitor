// SPDX-License-Identifier: GPL-3.0-only
// the shared page harness with the DPF screen
#ifndef APPS_DPF_PAGE_TEST_PAGE_HOST_HPP
#define APPS_DPF_PAGE_TEST_PAGE_HOST_HPP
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
#endif
