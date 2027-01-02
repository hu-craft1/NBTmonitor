// SPDX-License-Identifier: GPL-3.0-only
// page lifecycle harness for every Sport app; include it first, then the screen, then TEST_SPORT_FILES
#ifndef PLATFORM_SPORT_PAGE_TEST_HMI_HOST_HPP
#define PLATFORM_SPORT_PAGE_TEST_HMI_HOST_HPP
#define PLATFORM_SPORT_PAGE_LAUNCH_HPP
#define SPORT_PROOF_MS 300
#define RAM3_APPS_NOTICE "missing/notice"
#define SPORT_DRAW_PROOF_MS 400
#define RAM3_SPORT_WANT "test-sport-want"
#define RAM3_SPORT_DID "test-sport-did"
#define RAM3_SPORT_LOADED "test-sport-loaded"
#define RAM3_SPORT_PAGE_LOG "test-sport-page-log"
#include "platform/sport-page/sport-page.hpp"
#include <assert.h>
#include <atomic>
#define TEST_SPORT_FILES(library, tag)                                                                      \
    const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", library, "test-manifest", RAM3_SPORT_WANT, \
        RAM3_SPORT_DID, RAM3_SPORT_LOADED, RAM3_SPORT_PAGE_LOG, "test-sport-reader-log", tag)

namespace bmw {
class IDispatcher {};
class Bundle {};
static FocusHandler focus, refresh, choices[7], restart, uninstall, popup, popupButton;
static FocusHandler settings[sport_page::settings_menus], options[sport_page::settings_menus][4];
static unsigned raised, lowered;  // the watch's popup opened and closed
static char popupWords[8][sport_page::text_bytes];
static int ticks[sport_page::settings_menus][4];  // the radio buttons of each settings menu as sent last
static char title[64];
static char labels[258][sport_page::text_bytes];
static std::atomic<Runnable*> queue(0);
static CdsDelegate rpm, road;
struct Property {
    char name[64];
    unsigned interval_ms, gets;
    CdsDelegate handler;
};
static Property properties[12];
static unsigned requests, speedRequests, subscriptions, expected = 4;

template<class T> BasicString<T>::BasicString(const T* text) : characters_(const_cast<T*>(text)) {}
template<class T> BasicString<T>::~BasicString() {}
Parcel::Parcel() : storage_() {}
Parcel::Parcel(bool value) : storage_() { storage_[0] = value; }
bool Parcel::readBool(bool& state) const { state = storage_[0] != 0; return true; }
PluginApp::PluginApp(IDispatcher&, BasicString<char>, const Bundle&, const Bundle&) {}
PluginApp::~PluginApp() {}
bool PluginApp::start() { return true; }
void PluginApp::stop() {}
void PluginApp::addHandler(unsigned state, unsigned, const FocusHandler& handler) {
    if (state == 10) focus = handler;
    if (state == page_runtime::Popup::state) popup = handler;
    for (unsigned m = 0; m < sport_page::settings_menus; ++m)
        if (state == sport_page::settings_menu(m).state) settings[m] = handler;
}
void PluginApp::post(Runnable* task, unsigned delay_ms) {
    // A wall clock jump would strand any delayed refresh in the BMW queue.
    if (!delay_ms) assert(!queue.exchange(task));
}
// the real framework drops a reply whose property was never subscribed
void PluginApp::cdsGetPropertyAsync(BasicString<char>& name, const CdsDelegate& delegate) {
    assert(subscriptions == expected);
    if (expected == 1) assert(!strcmp(name.data(), "driving.speedActual"));
    unsigned i = 0;
    while (i < subscriptions && strcmp(properties[i].name, name.data())) ++i;
    assert(i < subscriptions && properties[i].handler.object == delegate.object);
    ++properties[i].gets;
    if (!strcmp(name.data(), "engine.RPMSpeed")) ++requests;
    if (!strcmp(name.data(), "driving.speedActual")) ++speedRequests;
}
void PluginApp::cdsAddPropertyChangedEventHandler(BasicString<char>& name, unsigned ms, const CdsDelegate& delegate) {
    assert(subscriptions < 12);
    Property& prop = properties[subscriptions];
    snprintf(prop.name, sizeof prop.name, "%s", name.data());
    prop.handler = delegate;
    prop.interval_ms = ms;
    prop.gets = 0;
    if (!strcmp(name.data(), "engine.RPMSpeed")) rpm = delegate;
    if (!strcmp(name.data(), "driving.speedActual")) road = delegate;
    ++subscriptions;
}
static void setFocus(bool active) {
    assert(focus.function(focus.object, Parcel(active)));
}
static void dispatch() {
    for (unsigned i = 0; i < 200 && !queue.load(); ++i) usleep(10000);
    Runnable* task = queue.exchange(0);
    assert(task);
    task->run();
}
}

namespace sport_page {
static unsigned readers, programs;
// the page ties its proofs to the library file it was loaded from
static void library(const char* contents) {
    unlink(files.library);
    const int fd = open(files.library, O_WRONLY | O_CREAT | O_EXCL, 0644);
    assert(fd >= 0 && write(fd, contents, strlen(contents)) == ssize_t(strlen(contents)) && !close(fd));
}
static pid_t launch(const char* program) {
    ++(program == files.reader ? readers : programs);
    return 9;
}
static bool alive(pid_t) { return false; }
}
namespace bmw {
static unsigned calls, rejected, id, models[258], rejectModel;
static unsigned order[1024], ordered;  // the models in the order they were written
static bool blur;
static const FocusHandler* meanwhile;  // a button pressed while the next image is written, once
ImageID::ImageID(unsigned value) { id = value; }
bool PluginApp::updateModel(unsigned model, const ImageID&) {
    assert(model >= 32 && model <= 257);
    ++calls;
    order[ordered++ % 1024] = model;
    if (blur) setFocus(false);
    if (const FocusHandler* button = meanwhile) meanwhile = 0, button->function(button->object, Parcel());
    if (model == rejectModel) return false;
    if (rejected) return --rejected, false;
    models[model] = id;
    return true;
}
void PluginApp::addHandler(unsigned action, const FocusHandler& button) {
    if (action == 21 || action == sport_page::restart_action) (action == 21 ? refresh : restart) = button;
    if (action >= 22 && action <= 28) choices[action - 22] = button;
    if (action == page_runtime::Popup::dismiss) popupButton = button;
    if (action == sport_page::uninstall_action) uninstall = button;
    for (unsigned m = 0, i; m < sport_page::settings_menus; ++m)  // i is past the end for another's action
        if ((i = action - sport_page::settings_menu(m).action) < sport_page::max_choices) options[m][i] = button;
}
bool PluginApp::updateModel(unsigned model, bool value) {
    const unsigned m = (model >= sport_page::settings_menu(1).tick) + (model >= sport_page::settings_menu(2).tick);
    const unsigned i = model - sport_page::settings_menu(m).tick;
    assert(i < sport_page::max_choices);
    ticks[m][i] = value;
    return true;
}
bool PluginApp::updateModel(unsigned model, const char* text) {
    order[ordered++ % 1024] = model;
    if (model == 4) snprintf(title, sizeof title, "%s", text);
    if (model >= 32 && model < 258) snprintf(labels[model], sizeof labels[model], "%s", text);
    const unsigned word = model - page_runtime::Popup::title_model;
    if (word < 8) snprintf(popupWords[word], sizeof popupWords[word], "%s", text);
    return true;
}
void PluginApp::triggerEvent(unsigned event) { raised += event == page_runtime::Popup::event; }
void PluginApp::triggerEvent(unsigned event, const Parcel&) { lowered += event == page_runtime::Popup::event; }
}
#include "platform/sport-page/test_signals_host.hpp"
#endif
