// SPDX-License-Identifier: GPL-3.0-only
// the real page with the app's screen: entering, the toolbar buttons and titles, leaving and entering again
#include <stdlib.h>
#include "apps/dpf/page/test_page_host.hpp"
#include "platform/sport-page/page.cpp"
#include "platform/sport-page/settings.cpp"
#include "platform/sport-page/watching.cpp"
#include "platform/sport-page/visit.cpp"
#include "platform/sport-page/draw.cpp"
#include "platform/sport-page/subscriptions.cpp"
#include "platform/sport-page/tick.cpp"

using namespace sport_page;

static void filter() {
    open(dpf_page::filter_page);
    assert(shows(dpf_page::monitor_backdrop, "DPF Monitor"));
    open(dpf_page::filter_page);
    assert(bmw::models[dpf_page::backdrop] == dpf_page::statistics_backdrop);
    assert(!strcmp(bmw::labels[dpf_page::stat_texts + 5], "-- / --  |  --"));
    const unsigned changed = bmw::calls;
    bmw::dispatch();
    assert(bmw::calls == changed);
    open(dpf_page::filter_page);
    assert(bmw::models[dpf_page::photo] == dpf_page::filter_image && !bmw::labels[dpf_page::stat_texts][0]);
}

static void others() {
    const char* const titles[] = {"Engine", "Turbo", "Injection", "Battery", "Gearbox"};
    for (unsigned i = 0; i < 5; ++i) {
        open(dpf_page::engine_page + i);
        assert(shows(dpf_page::page_backdrops + 2 * i, titles[i]));
        assert(bmw::models[dpf_page::picture] == dpf_page::pictures + i + 1);
        assert(bmw::models[dpf_page::faults_button] == dpf_page::faults_icon);
    }
    // the gearbox writes its figures as texts; the same button again keeps the page
    open(dpf_page::gearbox_page);
    assert(shows(dpf_page::page_backdrops + 8, "Gearbox"));
    assert(!strcmp(bmw::labels[dpf_page::clutch_texts], "    --"));
}

// the button of the fault codes turns into the bin; without a list the bin asks nothing and turns back
static void codes() {
    open(dpf_page::faults_page);
    assert(shows(dpf_page::faults_backdrop, "Fault Codes") && !bmw::labels[dpf_page::clutch_texts][0]);
    assert(bmw::models[dpf_page::faults_button] == dpf_page::faults_icon);
    assert(!strcmp(bmw::labels[dpf_page::count_text], "Reading the fault codes..."));
    const unsigned picture = bmw::models[dpf_page::picture];
    open(dpf_page::faults_page);
    assert(bmw::models[dpf_page::faults_button] == dpf_page::clear_icon);
    open(dpf_page::faults_page);
    assert(bmw::models[dpf_page::picture] == picture);
    assert(bmw::models[dpf_page::faults_button] == dpf_page::faults_icon);
    // another page takes the bin away
    open(dpf_page::faults_page);
    open(dpf_page::battery_page);
    assert(bmw::models[dpf_page::faults_button] == dpf_page::faults_icon);
    open(dpf_page::faults_page);
}

#include "apps/dpf/page/test_page_car_host.hpp"  // after what it tests

// the language is picked in the setup on the PC: a start reads it, and the car's menu does not offer it
static void languages() {
    put(DPF_LANGUAGE, "ro\n");
    const Dpf picked;
    assert(!strcmp(picked.title(), dpf_page::words_of(dpf_page::romanian).pages[dpf_page::welcome_page]));
    assert(picked.choices(0) == 2 && picked.choices(1) == 2 && picked.choices(2) == 2);
    unlink(DPF_LANGUAGE);
}

int main() {
    char dir[] = "dpf-page-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("first");
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Dpf screen;
    Page page(dispatcher, "test", bundle, bundle, screen);
    bmw::expected = dpf_page::Car::feeds;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(programs == 1 && !strcmp(bmw::title, "  Welcome"));
    assert(bmw::models[dpf_page::faults_button] == dpf_page::faults_icon);
    filter();
    others();
    codes();
    turns();
    settings();
    languages();
    // the page picked last is shown again on the next visit
    open(dpf_page::injection_page);
    bmw::setFocus(false);
    bmw::title[0] = 0;
    bmw::setFocus(true);
    bmw::dispatch();
    bmw::dispatch();
    assert(shows(dpf_page::page_backdrops + 4, "Injection") && programs == 2);
    welcome(screen);
    away();
    hazards();
    restarting();
    uninstalling();
    page.close();
    bmw::queue = 0;  // what was posted before stays in the dispatcher and does nothing
    usleep(190000);
    assert(!bmw::queue.load());
    uninstalled(dispatcher, bundle);
    puts("DPF page entry, buttons, titles and re-entry passed");
}
