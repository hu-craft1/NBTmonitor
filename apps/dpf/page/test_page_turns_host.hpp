// SPDX-License-Identifier: GPL-3.0-only
// the order in which a page left goes and the next one comes
#ifndef APPS_DPF_PAGE_TEST_PAGE_TURNS_HOST_HPP
#define APPS_DPF_PAGE_TEST_PAGE_TURNS_HOST_HPP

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

// another button pressed while a page is drawn: nothing more of that page is written, the next one comes
inline void interrupted() {
    open(dpf_page::engine_page);
    const unsigned mark = bmw::ordered;
    bmw::meanwhile = &bmw::choices[dpf_page::battery_page - 1];
    open(dpf_page::gearbox_page);
    unsigned images = 0;
    for (unsigned i = mark; i < bmw::ordered; ++i)
        images += bmw::order[i % 1024] >= dpf_page::backdrop && bmw::order[i % 1024] <= dpf_page::last_slot;
    assert(images == 1 && !bmw::labels[dpf_page::clutch_texts][0]);
    bmw::dispatch();
    assert(shows(dpf_page::page_backdrops + 6, "Battery"));
}

// leaving a page: its words and what goes away come first, then the new backdrop, and what is new after it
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
    const int figure = written(mark, dpf_page::soot_cells), ground = written(mark, dpf_page::backdrop);
    assert(figure >= 0 && ground >= 0 && figure < ground);
    // a text the new page words differently is cleared before its backdrop comes, and written after it
    mark = bmw::ordered;
    open(dpf_page::filter_page);
    const int cleared = written(mark, dpf_page::count_text);
    assert(cleared >= 0 && cleared < written(mark, dpf_page::backdrop));
    assert(strstr(bmw::labels[dpf_page::count_text], "Filter: -- km left"));
    interrupted();
}
#endif
