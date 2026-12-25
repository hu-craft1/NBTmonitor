// SPDX-License-Identifier: GPL-3.0-only
// the readings the pages show: the reader's record, their age, and the demand the page writes for the reader
#ifndef APPS_DPF_PAGE_VALUES_HPP
#define APPS_DPF_PAGE_VALUES_HPP
#include "apps/dpf/ram_files.h"
#include "apps/dpf/record.hpp"
#include <fcntl.h>
#include <unistd.h>

namespace dpf_page {
enum Tab { monitor, statistics };
enum Page { welcome_page, filter_page, engine_page, turbo_page, injection_page, battery_page, gearbox_page,
            faults_page, page_count };
// hold_ms: how long a page goes on showing an earlier reading while no newer one comes
enum { max_age_ms = 8000, hold_ms = 60000 };

inline const char* title(unsigned page) {
    static const char* const names[page_count] = {"Welcome", "DPF Monitor", "Engine", "Turbo", "Injection",
                                                  "Battery", "Gearbox", "Fault Codes"};
    return names[page];
}

// only the values of the page shown are asked for, so each comes back soon
inline dpf::mask_t wanted_metrics(unsigned page, unsigned tab, unsigned cylinders = 4) {
    using namespace dpf;
    const mask_t filter = bit(soot) | bit(ash) | bit(since_km) | bit(filter_temp) | bit(pressure_diff) |
                          bit(interval_km) | bit(regen_wanted) | bit(regen_locked) | bit(regen_status);
    // the welcome page shows the tyres and the cabin light, and reads the filter's values for when its page opens
    if (page == welcome_page) return tyre_metrics | bit(cabin_light) | filter;
    if (page == faults_page) return bit(fault_count);
    if (page == gearbox_page) return clutch_metrics;
    if (page == engine_page)
        return bit(rpm) | bit(coolant) | bit(fuel_temp) | bit(oil_pressure) | bit(oil_target) | bit(oil_level) |
               bit(oil_temp);
    if (page == turbo_page)
        return bit(boost) | bit(boost_target) | bit(turbo_speed) | bit(air_mass) | bit(intake_temp) |
               bit(charge_temp) | bit(ambient);
    if (page == injection_page)
        return bit(rpm) | bit(inj_quantity) | bit(fuel_flow) | bit(rail) | bit(fuel_temp) | bit(avg_consumption) |
               bit(rail_target) | bit(corr_1) | bit(corr_2) | bit(corr_3) | bit(corr_4) |
               (cylinders == 6 ? bit(corr_5) | bit(corr_6) : mask_t(0));
    if (page == battery_page)
        return bit(voltage) | bit(voltage_dde) | bit(current) | bit(battery_temp) | bit(alternator) |
               bit(outside_temp) | bit(battery_soc);
    if (tab == monitor) return filter;
    return bit(regen_count) | bit(interrupted) | bit(since_hours) | bit(since_fuel) | bit(soot_measured) |
           bit(soot_model) | bit(regen_wanted) | bit(regen_locked) | bit(filter_temp) | bit(catalyst_temp);
}

class Values {
public:
    Values() : since_ms_(0), live_(false) { memset(samples_, 0, sizeof samples_); }

    bool has(unsigned metric) const { return samples_[metric].stamp_ms != 0; }
    int value(unsigned metric) const { return samples_[metric].value; }

    // a reading of this moment: a remembered one does not count
    bool link() const { return live_; }

    // a reading counts when the reader took it during this visit and it is not older than max_age_ms
    void read(uint64_t ms, const char* path = RAM3_DPF_RECORD) {
        if (!since_ms_) since_ms_ = ms;
        char line[dpf::record_bytes];
        dpf::Sample record[dpf::metric_count];
        const int fd = open(path, O_RDONLY | O_NONBLOCK);
        ssize_t size = fd < 0 ? -1 : ::read(fd, line, sizeof line - 1);
        if (fd >= 0) close(fd);
        if (size <= 0) size = 0;
        line[size] = 0;
        const bool parsed = size && dpf::parse_record(line, record);
        live_ = false;
        for (unsigned i = 0; i < dpf::metric_count; ++i) {
            const bool fresh = parsed && record[i].stamp_ms >= since_ms_ && record[i].stamp_ms <= ms &&
                               ms - record[i].stamp_ms < uint64_t(max_age_ms);
            samples_[i] = fresh ? record[i] : dpf::Sample();
            live_ = live_ || fresh;
        }
    }

    // a page shows the last reading of each value at once, until the next one comes. the caller keeps them in last
    void recall(dpf::Sample* last, uint64_t ms, uint64_t shown_ms) {
        for (unsigned i = 0; i < dpf::metric_count; ++i) {
            if (samples_[i].stamp_ms) last[i] = samples_[i];
            else if (held(i, last[i], ms, shown_ms)) samples_[i] = last[i];
        }
    }

    // the reader works while this line is fresh and reads the metrics in its mask
    void demand(uint64_t ms, unsigned page, unsigned tab, const char* path = RAM3_DPF_DEMAND,
                unsigned cylinders = 4) const {
        char line[48], temporary[96];
        const int size = dpf::format_demand(line, sizeof line, ms, wanted_metrics(page, tab, cylinders));
        if (size <= 0 || snprintf(temporary, sizeof temporary, "%s.new", path) >= int(sizeof temporary)) return;
        const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) return;
        const bool written = write(fd, line, size) == size;
        if (close(fd) != 0 || !written || rename(temporary, path) != 0) unlink(temporary);
    }

private:
    // tyres and clutches keep their figures; the cabin light is only now; a regeneration's state stays hold_ms after
    // its reading; others go hold_ms after the page came up or after their reading. shown_ms is 0 while coming up
    static bool held(unsigned metric, const dpf::Sample& last, uint64_t ms, uint64_t shown_ms) {
        using namespace dpf;
        const mask_t state = bit(regen_status) | bit(regen_wanted) | bit(regen_locked);
        if (!last.stamp_ms || metric == cabin_light) return false;
        if (state & bit(metric)) return ms < last.stamp_ms + uint64_t(hold_ms);
        const uint64_t from = last.stamp_ms > shown_ms ? last.stamp_ms : shown_ms;
        return !shown_ms || ((tyre_metrics | clutch_metrics) & bit(metric)) || ms < from + uint64_t(hold_ms);
    }
    uint64_t since_ms_;
    bool live_;
    dpf::Sample samples_[dpf::metric_count];
};
}
#endif
