// SPDX-License-Identifier: GPL-3.0-only
// the real page with the app's screen, never shown: a regeneration brings the popup up, unless that is switched off
#include <stdlib.h>
#define DPF_CYLINDERS "test-dpf-cylinders"
#define DPF_ANIMATIONS "test-dpf-animations"
#define DPF_ALERT "test-dpf-alert"
#define DPF_READY "test-dpf-ready"
#define DPF_LANGUAGE "test-dpf-language"
#include "apps/dpf/ram_files.h"
#undef RAM3_DPF_DEMAND
#define RAM3_DPF_DEMAND "test-dpf-demand"
#undef RAM3_DPF_RECORD
#define RAM3_DPF_RECORD "test-dpf-record"
#define SPORT_WATCH_MS 100
#define SPORT_WATCH_FIRST_MS 100
#define POPUP_SHOWN_MS 300
#define POPUP_SEEN_MS 100
#define POPUP_AGAIN_MS 150
#define POPUP_WAIT_MS 400
#include "platform/sport-page/test_hmi_host.hpp"
#include "apps/dpf/page/dpf.hpp"
#include "platform/sport-page/page.cpp"
#include "platform/sport-page/settings.cpp"
#include "platform/sport-page/visit.cpp"
#include "platform/sport-page/draw.cpp"
#include "platform/sport-page/subscriptions.cpp"
#include "platform/sport-page/tick.cpp"
#include "platform/sport-page/watching.cpp"

using namespace sport_page;

TEST_SPORT_FILES("libDpf.so", "DPF");

// steps of the watch until what is waited for happens, at most ms of them
template<class Done> static void until(uint64_t ms, Done done, void (*before)() = 0) {
    const uint64_t end = page_runtime::now_ms() + ms;
    while (!done()) {
        if (before) before();
        bmw::dispatch();
        assert(page_runtime::now_ms() < end);
    }
}
static bool reading() { return programs != 0; }
template<unsigned times> static bool raised() { return bmw::raised == times; }
static bool lowered() { return bmw::lowered != 0; }

// the reader's record of this moment: a regeneration asked for, and the filter hot
static void burning() {
    dpf::Sample samples[dpf::metric_count];
    memset(samples, 0, sizeof samples);
    samples[dpf::regen_wanted].stamp_ms = samples[dpf::filter_temp].stamp_ms = page_runtime::now_ms();
    samples[dpf::regen_wanted].value = 1;
    samples[dpf::filter_temp].value = 610;
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const int fd = open(RAM3_DPF_RECORD, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(fd >= 0 && write(fd, line, size) == size && !close(fd));
}

static void press(const bmw::FocusHandler& button) { assert(button.function(button.object, bmw::Parcel())); }

static dpf::mask_t asked() {
    char line[48] = {};
    const int fd = open(RAM3_DPF_DEMAND, O_RDONLY);
    if (fd < 0) return 0;
    assert(read(fd, line, sizeof line - 1) > 0 && !close(fd));
    uint64_t ms = 0;
    dpf::mask_t mask = 0;
    assert(dpf::parse_demand(line, ms, mask));
    return mask;
}

// a popup that iDrive never brought up, or took away at once, is asked for again, three times in all
static void missed() {
    until(5000, raised<2>);
    assert(bmw::raised == 2 && bmw::popup.function(bmw::popup.object, bmw::Parcel(true)));
    assert(bmw::popup.function(bmw::popup.object, bmw::Parcel(false)));
    until(5000, raised<3>);
    for (unsigned i = 0; i < 8; ++i) bmw::dispatch();
    assert(bmw::raised == 3 && !bmw::lowered);
}

// the popup closes itself a while after it came up, and by its button
static void closing() {
    assert(bmw::popup.function(bmw::popup.object, bmw::Parcel(true)));
    const uint64_t shown = page_runtime::now_ms();
    until(5000, lowered);
    assert(page_runtime::now_ms() >= shown + 250);
    assert(bmw::popup.function(bmw::popup.object, bmw::Parcel(true)));
    press(bmw::popupButton);
    assert(bmw::lowered == 2);
    press(bmw::popupButton);  // a popup that is gone is not closed again
    assert(bmw::lowered == 2);
}

// started with the alert switched off: nothing runs, nothing is listened to and nothing is asked
static void untouched() {
    usleep(5 * SPORT_WATCH_MS * 1000);
    assert(!bmw::queue.load() && !bmw::subscriptions && !asked() && !programs);
    assert(bmw::settings[1].function(bmw::settings[1].object, bmw::Parcel(true)));
    assert(!bmw::ticks[1][0] && bmw::ticks[1][1]);
}

// OPTION > Settings > Regeneration alert: kept for the next start
static void switched(bool on) {
    press(bmw::options[1][!on]);
    assert(bool(bmw::ticks[1][0]) == on && bool(bmw::ticks[1][1]) == !on);
    const Dpf next;
    assert(next.watches() == on);
}

int main() {
    char folder[] = "/tmp/dpf-alert-XXXXXX";
    assert(mkdtemp(folder) && !chdir(folder));
    library("");
    const int proven = open(files.proven, O_WRONLY | O_CREAT, 0644);  // the app has started well before
    assert(proven >= 0 && !close(proven));
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    assert(Dpf().watches() && dpf_page::save_switch(DPF_ALERT, false));  // on until it is switched off
    Dpf screen;
    Page page(dispatcher, "test", bundle, bundle, screen);
    page.schedule();
    untouched();
    switched(true);
    // a car that has not said its engine runs is not asked anything
    for (unsigned i = 0; i < 3; ++i) bmw::dispatch();
    assert(bmw::subscriptions == 1 && !asked() && !programs && !bmw::raised);
    bmw::sample(800);
    until(5000, reading);  // nothing answers: the reader is started
    assert(asked() == dpf::watch_metrics && !readers && !bmw::raised);
    until(5000, raised<1>, burning);
    assert(!strcmp(bmw::popupWords[0], "DPF regeneration") && !strcmp(bmw::popupWords[1], "OK"));
    assert(!strcmp(bmw::popupWords[3], "The particulate filter is regenerating."));
    missed();
    closing();
    // stopping the engine ends the asking
    bmw::sample(0);
    unlink(RAM3_DPF_DEMAND);
    for (unsigned i = 0; i < 4; ++i) bmw::dispatch();
    assert(!asked() && bmw::raised == 3);
    // switched off with the engine running: no more questions
    switched(false);
    bmw::sample(800);
    for (unsigned i = 0; i < 4; ++i) bmw::dispatch();
    assert(!asked() && bmw::raised == 3);
    page.close();
    puts("DPF regeneration popup checks passed");
}
