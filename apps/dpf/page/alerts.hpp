// SPDX-License-Identifier: GPL-3.0-only
// the popup that tells a regeneration, also while no page of the app is shown
#ifndef APPS_DPF_PAGE_ALERTS_HPP
#define APPS_DPF_PAGE_ALERTS_HPP
#include "apps/dpf/page/options.hpp"
#include "apps/dpf/page/watch.hpp"

namespace dpf_page {
// what a shown page asks on top of its own values, without one more list of five than those need. only the ten of
// the injection page of four cylinders leave no room; the twelve of six cylinders take three lists anyway
inline dpf::mask_t watch_beside(unsigned page, const Values& v, unsigned cylinders) {
    using namespace dpf;
    if (page == injection_page && cylinders != 6) return 0;
    // the request alone, one byte: the status is left to the filter's pages, as a car may refuse it
    const mask_t asked = bit(regen_wanted);
    // the temperature tells whether the requested regeneration runs
    return v.has(regen_wanted) && v.value(regen_wanted) ? asked | bit(filter_temp) : asked;
}

// s and t with a cedilla, as in the page's other words
inline const sport_page::Message& regeneration_message(unsigned language) {
    static const sport_page::Message all[language_count] = {
        {"Regenerare DPF", {"Filtrul de particule se regenerează.", "Dacă poţi, mai condu câteva minute."}, "OK"},
        {"DPF regeneration", {"The particulate filter is regenerating.", "If you can, keep driving for a few minutes."},
         "OK"},
        {"Régénération FAP", {"Le filtre à particules se régénère.", "Si possible, roulez encore quelques minutes."},
         "OK"},
        {"DPF-Regeneration", {"Der Partikelfilter wird regeneriert.", "Wenn möglich, noch ein paar Minuten fahren."},
         "OK"}};
    return all[language < language_count ? language : unsigned(english)];
}
}

namespace sport_page {
class DpfAlerts : public DpfOptions {
public:
    // a car without its filter has nothing to tell, and with the alert switched off nothing is looked at
    bool watches() const { return fitted_ && !off_[alert]; }
    const Message* watch(uint64_t ms, bool shown, bool running, bool& start) {
        // a shown page reads anyway, so what it reads counts whether or not the car has said its engine runs
        const bool looking = watch_.step(ms, watches() && (running || shown));
        if (!watches()) return 0;
        // without a page shown a short look asks and reads now and then
        if (!shown) {
            if (!looking) return 0;
            dpf_page::Values::ask(ms, dpf::watch_metrics);
            unseen_.read(ms);
        }
        const bool begun = watch_.began(shown ? values_ : unseen_, ms);
        start = !shown && watch_.silent(ms);
        return begun ? &dpf_page::regeneration_message(language_) : 0;
    }

protected:
    DpfAlerts() : fitted_(dpf_page::load_switch(DPF_FILTER)) {}
    ~DpfAlerts() {}
    bool fitted_;  // the particulate filter: without it the installer left out its button and its words
    dpf_page::Values values_;  // of the shown page
    dpf_page::Watch watch_;

private:
    dpf_page::Values unseen_;  // of a look while no page is shown
};
}
#endif
