// SPDX-License-Identifier: GPL-3.0-only
// the screen of the app: welcome, the filter's two tabs, four pages of values, the gearbox and the fault codes
#ifndef APPS_DPF_PAGE_DPF_HPP
#define APPS_DPF_PAGE_DPF_HPP
#include "apps/dpf/home.h"
#include "apps/dpf/page/actions.hpp"
#include "apps/dpf/page/car.hpp"
#include "apps/dpf/page/models.hpp"
#include "apps/dpf/page/opening.hpp"
#include "apps/dpf/page/switching.hpp"
#include "apps/dpf/page/texts.hpp"
#include "platform/sport-page/sport-page.hpp"

namespace sport_page {
class Dpf : public DpfSwitch {
public:
    Dpf() : page_(dpf_page::welcome_page), tab_(dpf_page::monitor), beat_(0), rows_(0), since_ms_(0), now_ms_(0),
            shown_ms_(0), cylinders_(dpf_page::load_cylinders(DPF_CYLINDERS)),
            oil_(dpf_page::load_oil(DPF_OIL_SENSOR)), last_(), faults_(),
            last_faults_(), car_(), opening_(), actions_(), texts_() {
        texts_.speak(language_);
    }
    unsigned first() const { return dpf_page::Models::start; }
    unsigned count() const { return dpf_page::Models::size; }
    unsigned readings() const { return 0; }
    const char* program() const { return DPF_PROGRAM; }
    bool reads() const { return values_.link(); }
    unsigned pages() const { return dpf_page::page_count; }
    const char* title() const { return dpf_page::words_of(language_).pages[page_]; }
    const Feed* feed(unsigned i) const {
        // asked once per visit: asking again and again for what a car does not answer can hold the screen up
        static const Feed feeds[dpf_page::Car::feeds] = {
            {"controls.lights", 200, 0, false}, {"controls.headlights", 200, 0, false},
            {"sensors.doors", 200, 0, false}, {"sensors.trunk", 200, 0, false},
            {"sensors.lid", 200, 0, false}, {"controls.turnSignal", 50, 0, false}};
        return i < dpf_page::Car::feeds ? &feeds[i] : 0;
    }
    void deliver(unsigned i, const char* text, uint64_t ms) { car_.deliver(i, text, ms); }
    const char* report() { return car_.report(); }
    // the indicators of the welcome page keep the car's time, not the page's beat
    unsigned due_ms(uint64_t ms) const { return page_ == dpf_page::welcome_page ? car_.due_ms(ms) : 0; }
    bool urgent() { return car_.changed() && page_ == dpf_page::welcome_page; }

    // the page stays the one picked last; the filter's page opens on its Monitor tab
    void enter() {
        tab_ = dpf_page::monitor;
        rows_ = 0;
        since_ms_ = shown_ms_ = 0;
        values_ = dpf_page::Values();
        faults_ = dpf::Faults();
        actions_.cancel();
        opening_.rest();
        xdrive_.shown();
    }
    // the first button: the welcome page
    void flag() { pick(dpf_page::welcome_page); }
    // the filter's button again shows the other tab, the fault codes' button does faultsAgain()
    void pick(unsigned page) {
        const bool again = page == page_;
        if (again && page == dpf_page::faults_page) return faultsAgain();
        if (page == dpf_page::welcome_page) again ? xdrive_.press() : xdrive_.shown();
        tab_ = again && page == dpf_page::filter_page && tab_ == dpf_page::monitor ? dpf_page::statistics
                                                                                   : dpf_page::monitor;
        rows_ = 0;
        if (!again) actions_.cancel();
        if (!again) shown_ms_ = 0;
        page_ = page;
    }
    void expire(uint64_t ms) {
        if (!since_ms_) since_ms_ = ms;
        if (!shown_ms_) shown_ms_ = ms;
        now_ms_ = ms;
        values_.read(ms);
        const dpf::mask_t beside = watches() ? dpf_page::watch_beside(page_, values_, cylinders_) : 0;
        values_.demand(ms, page_, tab_, RAM3_DPF_DEMAND, cylinders_, fitted_, beside, oil_);
        if (page_ == dpf_page::faults_page) faults_ = dpf_page::read_faults(since_ms_, ms);
        if (actions_.renew(faults_, last_faults_)) rows_ = 0;  // none is cleared that was not shown
        if (faults_.stamp_ms) last_faults_ = faults_;
        if (page_ == dpf_page::faults_page) actions_.step(ms, faults_);
        switching(ms, page_ == dpf_page::welcome_page);
    }
    // each refresh is one beat of what moves; without animations the beat stays at the first drawing
    void select(const SportData&, unsigned* ids) {
        dpf_page::Scene scene = this->scene();
        opening_.move(scene, off_[animations]);
        dpf_page::Values shown = values_;
        shown.recall(last_, now_ms_, shown_ms_);
        const unsigned beat = off_[animations] ? 0 : ++beat_;
        copy(dpf_page::Models(shown, page_, tab_, beat, scene), ids);
        texts_.compose(page_, scene, listed(), rows_, shown, tab_);
    }
    // the backdrop and the large pictures, so that a page picked is there before its figures
    bool early(unsigned i) const {
        using namespace dpf_page;
        const unsigned model = first() + i;
        return model == backdrop || model == split_backdrop || model == picture || model == moving ||
               model == photo || model == load || model == percent || model == percent + 1;
    }
    void blank(unsigned* ids) {
        copy(dpf_page::Models(dpf_page::Values(), dpf_page::welcome_page, dpf_page::monitor), ids);
    }
    unsigned texts() const { return dpf_page::Texts::count; }
    unsigned textModel(unsigned i) const { return dpf_page::Texts::model(i); }
    const char* text(unsigned i) const { return texts_.at(i); }
    unsigned iconModel() const { return dpf_page::faults_button; }
    unsigned icon() const { return actions_.armed() ? dpf_page::clear_icon : dpf_page::faults_icon; }

private:
    // the next five codes first; after the last ones the button turns into the bin, and the bin asks
    void faultsAgain() {
        if (!actions_.armed() && !actions_.dialog() && rows_ + 1 < dpf_page::Texts::pages(listed().listed())) {
            ++rows_;
            return;
        }
        rows_ = 0;
        if (listed().count == listed().listed()) actions_.press();  // a longer list is shown but never cleared
    }
    // the fault codes read last show while the next list is on its way; only a fresh one can be cleared
    const dpf::Faults& listed() const {
        const bool held = !shown_ms_ || now_ms_ < shown_ms_ + uint64_t(dpf_page::hold_ms);
        return !faults_.stamp_ms && held && dpf_page::recent(last_faults_.stamp_ms, now_ms_) ? last_faults_ : faults_;
    }
    dpf_page::Scene scene() const {
        dpf_page::Scene scene;
        scene.doors = car_.doors();
        scene.lights = car_.lights();
        scene.hood = car_.hood();
        scene.boot = car_.boot();
        scene.turns = car_.lit(now_ms_);
        scene.cabin = values_.has(dpf::cabin_light) && values_.value(dpf::cabin_light) != 0;
        scene.dialog = actions_.dialog();
        scene.cylinders = cylinders_;
        scene.oil = oil_;
        scene.xdrive = xdrive_.pill();
        scene.xline = xdrive_.line();
        return scene;
    }
    unsigned page_, tab_, beat_, rows_;
    uint64_t since_ms_, now_ms_, shown_ms_;  // shown_ms_: when this page came up, 0 until the first look after it
    unsigned cylinders_;  // of the engine, four or six: the installer also put the matching picture here
    unsigned oil_;        // what tells the oil's pressure: a sensor, a switch or nothing, see choices.hpp
    dpf::Sample last_[dpf::metric_count];  // the last reading of each value, kept from one visit to the next
    dpf::Faults faults_, last_faults_;
    dpf_page::Car car_;
    dpf_page::Opening opening_;
    dpf_page::Actions actions_;
    dpf_page::Texts texts_;
};
}
#endif
