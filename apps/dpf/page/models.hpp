// SPDX-License-Identifier: GPL-3.0-only
// select the installed digit, caption, picture and backdrop images for the readings of one page and tab
#ifndef APPS_DPF_PAGE_MODELS_HPP
#define APPS_DPF_PAGE_MODELS_HPP
#include "apps/dpf/page/pages.hpp"
#include "apps/dpf/page/scene.hpp"
#include "platform/sport-page/images.hpp"

namespace dpf_page {
struct Models : sport_page::ImageSet<backdrop, last_slot> {
    enum { size = last_slot - backdrop + 1 };

    // a value wider than its cells shows the widest one, never its low digits
    void whole(unsigned model, unsigned base, unsigned cells, int value, bool valid) {
        int widest = 1;
        for (unsigned i = 0; i < cells; ++i) widest *= 10;
        number(model, base, cells, value >= widest ? widest - 1 : value, valid);
    }

    void tenths(unsigned model, unsigned base, unsigned cells, int value, bool valid) {
        int widest = 10;
        for (unsigned i = 0; i < cells; ++i) widest *= 10;
        if (value >= widest) value = widest - 1;
        number(model, base, cells, value / 10, valid);
        if (valid && value < 0 && value > -10) at(model+1) = base + 10;
        at(model+cells) = base + 12 + (valid ? (value < 0 ? -value : value) % 10 : 10);
    }

    void hide(unsigned model, unsigned base, unsigned cells, bool fraction = false) {
        for (unsigned i = 0; i < cells; ++i) at(model+i) = base + 11;
        if (fraction) at(model+cells) = base + 22;
    }

    void monitorValues(const Values& v) {
        using namespace dpf;
        tenths(soot_cells, monitor_digits, 2, v.value(soot), v.has(soot));
        tenths(ash_cells, monitor_digits, 2, v.value(ash), v.has(ash));
        whole(since_km_cells, monitor_digits, 4, v.value(dpf::since_km), v.has(dpf::since_km));
        whole(filter_cells, monitor_digits, 3, v.value(filter_temp), v.has(filter_temp));
        whole(pressure_cells, monitor_digits, 3, v.value(pressure_diff), v.has(pressure_diff));
        whole(interval_cells, monitor_digits, 4, v.value(interval_km), v.has(interval_km));
        // the picture and the percentage show how full the filter is
        const int percentage = level(v.value(soot), soot_full_tenths, 100);
        at(photo) = filter_image;
        at(load) = soot_load + (v.has(soot) ? level(v.value(soot), soot_full_tenths, load_steps) : 0);
        whole(percent, big_digits, 3, percentage, v.has(soot));
    }

    void hideMonitor() {
        hide(soot_cells, monitor_digits, 2, true);
        hide(ash_cells, monitor_digits, 2, true);
        hide(since_km_cells, monitor_digits, 4);
        hide(filter_cells, monitor_digits, 3);
        hide(pressure_cells, monitor_digits, 3);
        hide(interval_cells, monitor_digits, 4);
        hide(percent, big_digits, 3);
        at(photo) = no_filter;
        at(load) = no_load;
    }

    // the picture and the cylinder corrections belong to the other pages
    void nothingExtra() {
        at(picture) = pictures;
        for (unsigned i = 0; i < corr_boxes; ++i) at(corr_cells + i) = corr_blank;
    }

    // the welcome page, the fault codes, the four pages with cards and the gearbox, whose figures are texts
    void otherPage(const Values& v, unsigned page, const Scene& scene) {
        if (page == welcome_page) {
            welcome_images(ids, v, scene);
        } else if (page == faults_page) {
            at(backdrop) = faults_backdrop;
            at(split_backdrop) = faults_split;
        } else {
            at(backdrop) = page_backdrops + 2 * (page - engine_page);
            at(split_backdrop) = page_backdrops + 2 * (page - engine_page) + 1;
            at(picture) = page == injection_page && scene.cylinders == 6 ? unsigned(pictures_six)
                                                                       : pictures + page - engine_page + 1;
            if (page != gearbox_page) page_values(ids, v, page, scene.cylinders);
        }
    }


    Models(const Values& v, unsigned page, unsigned tab, unsigned beat = 0, const Scene& scene = Scene()) {
        nothingExtra();
        at(moving) = motion(v, page, tab, beat);
        // the Statistics tab's figures are texts over its own backdrop
        const bool first = tab == monitor || page != filter_page;
        at(backdrop) = first ? monitor_backdrop : statistics_backdrop;
        at(split_backdrop) = first ? split_monitor_backdrop : split_statistics_backdrop;
        if (page != filter_page) {
            hideMonitor();
            otherPage(v, page, scene);
        } else if (first) {
            monitorValues(v);
            at(picture) = regen_pill(v);
        } else {
            hideMonitor();
        }
        if (scene.dialog != no_dialog) at(picture) = dialogs + scene.dialog - 1;  // over the fault table
    }
};
}
#endif
