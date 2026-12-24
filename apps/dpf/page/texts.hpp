// SPDX-License-Identifier: GPL-3.0-only
// the words the text models show: the fault table, the gearbox's figures and the Statistics tab's rows
#ifndef APPS_DPF_PAGE_TEXTS_HPP
#define APPS_DPF_PAGE_TEXTS_HPP
#include "apps/dpf/faults.hpp"
#include "apps/dpf/page/fault_names.hpp"
#include "apps/dpf/page/scene.hpp"
#include <stdlib.h>
#include <string.h>

namespace dpf_page {
class Texts {
public:
    enum { count = text_end - entry_texts, bytes = 80 };
    Texts() { clear(); }
    const char* at(unsigned i) const { return text_[i]; }
    static unsigned model(unsigned i) { return entry_texts + i; }

    // screen: which rows of fault codes, five at a time
    void compose(unsigned page, const Scene& scene, const dpf::Faults& faults, unsigned screen,
                 const Values& values = Values(), unsigned tab = monitor) {
        clear();
        if (page == faults_page && scene.dialog == no_dialog) rows(faults, screen);
        if (page == gearbox_page) clutches(values);
        if (page == filter_page && tab == statistics) history(values);
    }
    // the screens the fault table needs for its codes
    static unsigned pages(unsigned listed) { return (listed + fault_rows - 1) / fault_rows; }

private:
    void clear() {
        for (unsigned i = 0; i < count; ++i) text_[i][0] = 0;
    }
    char* slot(unsigned model) { return text_[model - entry_texts]; }

    void rows(const dpf::Faults& faults, unsigned screen) {
        if (!faults.stamp_ms) {
            snprintf(slot(count_text), bytes, "Reading the fault codes...");
            return;
        }
        const unsigned listed = faults.listed();
        const unsigned first = listed ? screen * fault_rows % (pages(listed) * fault_rows) : 0;
        for (unsigned row = 0; row < fault_rows && first + row < listed; ++row) {
            const uint32_t entry = faults.code[first + row];
            const unsigned status = entry & 0xFF;
            const char* state = status & dpf::fault_failed_now ? "Active" :
                                status & dpf::fault_confirmed ? "Stored" : "Pending";
            snprintf(slot(entry_texts + row), bytes, "%06lX   %s", (unsigned long)(entry >> 8), fault_name(entry >> 8));
            snprintf(slot(state_texts + row), bytes, "%s", state);
        }
        if (!faults.count) snprintf(slot(count_text), bytes, "No fault codes in the engine control unit");
        else if (pages(listed) == 1)
            snprintf(slot(count_text), bytes, "%u fault code%s in the engine control unit", faults.count,
                     faults.count == 1 ? "" : "s");
        else
            snprintf(slot(count_text), bytes, "%u fault codes, page %u of %u: press the button again", faults.count,
                     first / fault_rows + 1, pages(listed));
    }

    // five fill pressures in mbar, then five rapid fill times in ms; the units are drawn on the page
    void clutches(const Values& v) {
        for (unsigned i = 0; i < 10; ++i) {
            const unsigned metric = dpf::fill_a + i;
            char* out = slot(clutch_texts + i);
            // two spaces for each missing digit put the figures against their unit
            char figure[16] = "--";
            if (v.has(metric)) snprintf(figure, sizeof figure, "%d", v.value(metric));
            const int missing = (i < 5 ? 4 : 3) - int(strlen(figure));
            snprintf(out, bytes, "%*s%s", missing > 0 ? 2 * missing : 0, "", figure);
        }
    }

    // a figure of the Statistics tab: a whole one, or with tenths as the reading holds them
    struct Figure {
        char text[16];
        Figure(const Values& v, unsigned metric, bool tenths = false) {
            const int value = v.value(metric);
            if (!v.has(metric)) snprintf(text, sizeof text, "--");
            else if (!tenths) snprintf(text, sizeof text, "%d", value);
            else snprintf(text, sizeof text, "%s%d.%d", value < 0 ? "-" : "", abs(value) / 10, abs(value) % 10);
        }
    };
    static const char* answer(const Values& v, unsigned metric) {
        return !v.has(metric) ? "--" : v.value(metric) ? "yes" : "no";
    }

    // one line for each row of the Statistics tab, beside the names drawn on it
    void history(const Values& v) {
        using namespace dpf;
        snprintf(slot(stat_texts), bytes, "%s", Figure(v, regen_count).text);
        snprintf(slot(stat_texts + 1), bytes, "%s", Figure(v, interrupted).text);
        snprintf(slot(stat_texts + 2), bytes, "%s h  |  %s l", Figure(v, since_hours, true).text,
                 Figure(v, since_fuel, true).text);
        snprintf(slot(stat_texts + 3), bytes, "%s g  /  %s g", Figure(v, soot_measured, true).text,
                 Figure(v, soot_model, true).text);
        snprintf(slot(stat_texts + 4), bytes, "%s  /  %s", answer(v, regen_wanted), answer(v, regen_locked));
        snprintf(slot(stat_texts + 5), bytes, "%s / %s  |  %s", Figure(v, filter_temp).text,
                 Figure(v, catalyst_temp).text, v.link() ? "MOST" : "--");
    }

    char text_[count][bytes];
};
}
#endif
