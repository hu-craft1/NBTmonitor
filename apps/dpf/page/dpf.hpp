// SPDX-License-Identifier: GPL-3.0-only
// the screen of the app: welcome, the filter's two tabs, four pages of values, the gearbox and the fault codes
#ifndef APPS_DPF_PAGE_DPF_HPP
#define APPS_DPF_PAGE_DPF_HPP
#include "apps/dpf/home.h"
#include "apps/dpf/page/actions.hpp"
#include "apps/dpf/page/car.hpp"
#include "apps/dpf/page/models.hpp"
#include "apps/dpf/page/settings.hpp"
#include "apps/dpf/page/texts.hpp"
#include "platform/sport-page/sport-page.hpp"

namespace sport_page {
class Dpf : public Screen {
public:
    Dpf() : page_(dpf_page::welcome_page), tab_(dpf_page::monitor), beat_(0), rows_(0), since_ms_(0), now_ms_(0),
            shown_ms_(0), settings_(dpf_page::load_settings(DPF_SETTINGS)), values_(), last_(), faults_(),
            last_faults_(), car_(), actions_(), texts_() {}
    unsigned first() const { return dpf_page::Models::start; }
    unsigned count() const { return dpf_page::Models::size; }
    unsigned readings() const { return 0; }
    const char* program() const { return DPF_PROGRAM; }
    unsigned pages() const { return dpf_page::page_count; }
    const char* title() const { return dpf_page::title(page_); }
    // OPTION > Settings: four cylinders, six cylinders and the animations
    unsigned boxes() const { return 3; }
    unsigned setting() const { return settings_; }
    bool ticked(unsigned setting, unsigned box) const {
        if (box == 2) return !(setting & dpf_page::no_animations);
        return (box == 1) == ((setting & dpf_page::six_cylinders) != 0);
    }
    unsigned pressed(unsigned setting, unsigned box) const {
        if (box == 2) return setting ^ dpf_page::no_animations;
        return box ? setting | dpf_page::six_cylinders : setting & ~unsigned(dpf_page::six_cylinders);
    }
    void choose(unsigned setting) { settings_ = setting; }
    bool store(unsigned setting) const { return dpf_page::save_settings(DPF_SETTINGS, setting); }
    const Feed* feed(unsigned i) const {
        static const Feed feeds[dpf_page::Car::feeds] = {
            {"controls.lights", 200, 2000, false}, {"controls.headlights", 200, 2000, false},
            {"sensors.doors", 200, 2000, false}, {"sensors.trunk", 200, 2000, false},
            {"sensors.lid", 200, 2000, false}, {"controls.turnSignal", 50, 2000, false}};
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
    }
    // the first button: the welcome page
    void flag() { pick(dpf_page::welcome_page); }
    // the filter's button again shows the other tab, the fault codes' button does faultsAgain()
    void pick(unsigned page) {
        const bool again = page == page_;
        if (again && page == dpf_page::faults_page) return faultsAgain();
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
        values_.demand(ms, page_, tab_, RAM3_DPF_DEMAND, cylinders());
        if (page_ == dpf_page::faults_page) faults_ = dpf_page::read_faults(since_ms_, ms);
        if (faults_.stamp_ms) last_faults_ = faults_;
        if (page_ == dpf_page::faults_page) actions_.step(ms, faults_);
    }
    // each refresh is one beat of what moves; without animations the beat stays at the first drawing
    void select(const SportData&, unsigned* ids) {
        const dpf_page::Scene scene = this->scene();
        dpf_page::Values shown = values_;
        shown.recall(last_, now_ms_, shown_ms_);
        const unsigned beat = settings_ & dpf_page::no_animations ? 0 : ++beat_;
        copy(dpf_page::Models(shown, page_, tab_, beat, scene), ids);
        texts_.compose(page_, scene, listed(), rows_, shown, tab_);
    }
    // the backdrop and the large pictures, so that a page picked is there before its figures
    bool early(unsigned i) const {
        using namespace dpf_page;
        const unsigned model = first() + i;
        return model == backdrop || model == split_backdrop || model == picture || model == moving ||
               model == photo || model == load;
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
        if (!actions_.armed() && rows_ + 1 < dpf_page::Texts::pages(listed().listed())) {
            ++rows_;
            return;
        }
        rows_ = 0;
        actions_.press();
    }
    // the fault codes read last show while the next list is on its way; only a fresh one can be cleared
    const dpf::Faults& listed() const {
        const bool held = !shown_ms_ || now_ms_ < shown_ms_ + uint64_t(dpf_page::hold_ms);
        return !faults_.stamp_ms && held ? last_faults_ : faults_;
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
        scene.cylinders = cylinders();
        return scene;
    }
    unsigned cylinders() const { return settings_ & dpf_page::six_cylinders ? 6 : 4; }
    unsigned page_, tab_, beat_, rows_;
    uint64_t since_ms_, now_ms_, shown_ms_;  // shown_ms_: when this page came up, 0 until the first look after it
    unsigned settings_;  // OPTION > Settings, as settings.hpp numbers them
    dpf_page::Values values_;
    dpf::Sample last_[dpf::metric_count];  // the last reading of each value, kept from one visit to the next
    dpf::Faults faults_, last_faults_;
    dpf_page::Car car_;
    dpf_page::Actions actions_;
    dpf_page::Texts texts_;
};
}
#endif
