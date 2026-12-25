// SPDX-License-Identifier: GPL-3.0-only
// the DPF readings and the two lines the page and its diagnostic program exchange in RAM
#ifndef APPS_DPF_RECORD_HPP
#define APPS_DPF_RECORD_HPP
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace dpf {
// each reading is a whole number in the unit its name implies, a tenth where the page shows one decimal
// the first metric_engine readings are the filter's, then come the ones of the engine, turbo, injection and battery
enum Metric {
    soot, ash, since_km, filter_temp, pressure_diff, interval_km, regen_count, interrupted,
    since_hours, since_fuel, soot_measured, soot_model, regen_wanted, regen_locked, catalyst_temp, regen_status,
    rpm, coolant, fuel_temp, oil_pressure, oil_target, oil_level, oil_temp,
    boost, boost_target, turbo_speed, air_mass, intake_temp, charge_temp, ambient,
    inj_quantity, fuel_flow, rail, rail_target, avg_consumption, corr_1, corr_2, corr_3, corr_4, corr_5, corr_6,
    voltage, voltage_dde, current, battery_temp, alternator, outside_temp, battery_soc,
    tyre_fl, tyre_fr, tyre_rl, tyre_rr,  // tyres in tenths of a bar
    // the gearbox's adaptation of clutches A to E: fill pressures in mbar, then rapid fill times in ms
    fill_a, fill_b, fill_c, fill_d, fill_e, rapid_a, rapid_b, rapid_c, rapid_d, rapid_e,
    cabin_light, fault_count, metric_count,
    metric_engine = rpm, metric_other = tyre_fl
};
typedef unsigned long long mask_t;  // one bit for each metric
inline mask_t bit(unsigned metric) { return mask_t(1) << metric; }
const mask_t all_metrics = ~mask_t(0) >> (64 - metric_count);  // at most 64 metrics
const mask_t dpf_metrics = (mask_t(1) << metric_engine) - 1;
// the single values of the engine control unit, without the tyre pressures and the fault codes
const mask_t value_metrics = (mask_t(1) << metric_other) - 1;
const mask_t tyre_metrics = mask_t(15) << tyre_fl;
const mask_t clutch_metrics = mask_t(1023) << fill_a;
// the values an F10 B47 refused until its extended session had been asked for: they alone decide whether to ask
// for it, since another value of the filter may answer without it
const mask_t locked_metrics = (mask_t(1) << soot) | (mask_t(1) << ash) | (mask_t(1) << since_km) |
                              (mask_t(1) << filter_temp) | (mask_t(1) << pressure_diff) |
                              (mask_t(1) << interval_km) | (mask_t(1) << regen_count) |
                              (mask_t(1) << interrupted) | (mask_t(1) << since_hours);
// the readings of the filter's monitor page: until one of them answers, the engine is asked for nothing else
const mask_t monitor_metrics = (mask_t(1) << soot) | (mask_t(1) << ash) | (mask_t(1) << since_km) |
                               (mask_t(1) << filter_temp) | (mask_t(1) << pressure_diff) |
                               (mask_t(1) << interval_km);

struct Sample {
    uint64_t stamp_ms;  // zero when missing
    int value;
};

namespace detail {
inline bool number(const char*& p, long long& out, bool signed_value, long long limit = 1000000000000LL) {
    const bool negative = signed_value && *p == '-';
    if (negative) ++p;
    if (*p < '0' || *p > '9' || (*p == '0' && p[1] >= '0' && p[1] <= '9')) return false;
    long long n = 0;
    do {
        const int digit = *p++ - '0';
        if (n > (limit - digit) / 10) return false;
        n = n * 10 + digit;
    } while (*p >= '0' && *p <= '9');
    out = negative ? -n : n;
    return true;
}

// a mask may use all 64 bits, more than number() holds
inline bool bits(const char*& p, mask_t& out) {
    if (*p < '0' || *p > '9' || (*p == '0' && p[1] >= '0' && p[1] <= '9')) return false;
    mask_t n = 0;
    do {
        const unsigned digit = *p++ - '0';
        if (n > (~mask_t(0) - digit) / 10) return false;
        n = n * 10 + digit;
    } while (*p >= '0' && *p <= '9');
    out = n;
    return true;
}

inline bool space(const char*& p) {
    if (*p != ' ') return false;
    ++p;
    return true;
}
}

enum { record_bytes = 2048 };  // room for the longest record line

// "D1" and one "<ms> <value>" pair per metric, in the order above
inline int format_record(char* line, size_t size, const Sample* samples) {
    int used = snprintf(line, size, "D1");
    for (unsigned i = 0; i < metric_count && used > 0 && size_t(used) < size; ++i) {
        const unsigned long long ms = samples[i].stamp_ms;
        used += snprintf(line + used, size - used, " %llu %d", ms, samples[i].value);
    }
    if (used <= 0 || size_t(used) + 2 > size) return -1;
    line[used++] = '\n';
    line[used] = 0;
    return used;
}

inline bool parse_record(const char* line, Sample* out) {
    if (!line || strncmp(line, "D1", 2)) return false;
    const char* p = line + 2;
    Sample parsed[metric_count];
    for (unsigned i = 0; i < metric_count; ++i) {
        long long ms, value;
        if (!detail::space(p) || !detail::number(p, ms, false) || !detail::space(p) ||
            !detail::number(p, value, true) || value < -1000000 || value > 1000000) return false;
        parsed[i].stamp_ms = (uint64_t)ms;
        parsed[i].value = int(value);
    }
    if (*p++ != '\n' || *p) return false;
    memcpy(out, parsed, sizeof parsed);
    return true;
}

// the page asks for the metrics in the mask and repeats the line while it needs them
inline int format_demand(char* line, size_t size, uint64_t ms, mask_t mask) {
    return snprintf(line, size, "D1 %llu %llu\n", (unsigned long long)ms, mask);
}

inline bool parse_demand(const char* line, uint64_t& ms, mask_t& mask) {
    long long stamp;
    mask_t wanted;
    if (!line || strncmp(line, "D1", 2)) return false;
    const char* p = line + 2;
    if (!detail::space(p) || !detail::number(p, stamp, false) || !stamp || !detail::space(p) ||
        !detail::bits(p, wanted) || !wanted || (wanted & ~all_metrics) || *p++ != '\n' || *p) return false;
    ms = (uint64_t)stamp;
    mask = wanted;
    return true;
}
}
#endif
