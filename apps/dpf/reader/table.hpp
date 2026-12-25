// SPDX-License-Identifier: GPL-3.0-only
// the control unit values the reader asks for: identifiers, width and scale of each, defaults for N57, B47, N47
#ifndef APPS_DPF_READER_TABLE_HPP
#define APPS_DPF_READER_TABLE_HPP
#include "apps/dpf/reader/wake.hpp"
#include "apps/dpf/record.hpp"

namespace dpf_reader {
// tyre, lamp, clutch and list replies have widths of their own to mark them, the other widths are 1, 2 and 4
enum { kTyreBytes = 10, kLampBytes = 9, kClutchBytes = 11, kListBytes = 12 };
// clutches B to E come in the reply for clutch A, so they are not asked for
const dpf::mask_t kFollowers = (dpf::mask_t(15) << dpf::fill_b) | (dpf::mask_t(15) << dpf::rapid_b);
// computed from other readings, so not asked for either
const dpf::mask_t kDerived = dpf::mask_t(1) << dpf::fuel_flow;
struct Spec {
    const char* name;
    unsigned did, width;  // a did of zero is not read
    bool is_signed;
    double mul, add;  // the metric is raw * mul + add
    int low, high;  // the plausible metrics
    unsigned spare[2];  // other identifiers of the same value, asked in turn when the unit refuses the one before

    unsigned choices() const { return !did ? 0 : 1 + (spare[0] != 0) + (spare[1] != 0); }
    unsigned choice(unsigned n) const { return n ? spare[n - 1] : did; }
};

struct Table {
    Spec at[dpf::metric_count];
    bool list;  // the engine pages' values are read through the unit's list under F302

    static unsigned tyres(unsigned did) { return (unsigned(kTyreEcu) << 24) | did; }
    static unsigned body(unsigned did) { return (unsigned(kBodyEcu) << 24) | did; }
    static unsigned gears(unsigned did) { return (unsigned(kGearEcu) << 24) | did; }

    Table() : list(true) {
        // 0x44xx: N57 DDE7.3, B47 DDE8.3 and some N47; the other N47 answer to the 0x03xx and 0x04xx ones
        static const Spec defaults[dpf::metric_count] = {
            {"soot", 0x44BE, 2, false, 0.15259, 0, 0, 2000, {0x03EA, 0}},
            {"ash", 0x44BD, 2, false, 0.15259, 0, 0, 2000, {0x03E9, 0}},
            {"since_km", 0x44BF, 4, false, 0.001, 0, 0, 999999, {0x03EB, 0}},
            {"filter_temp", 0x44EF, 2, false, 0.031281, -50, -40, 1200, {0x041B, 0}},
            {"pressure_diff", 0x44F8, 2, false, 0.045777, -1000, -200, 1500, {0x0424, 0}},
            {"interval_km", 0x44C7, 2, false, 1, 0, 0, 65535, {0x03F3, 0}},
            {"regen_count", 0x44B8, 2, false, 1, 0, 0, 65535, {0x0407, 0}},
            {"interrupted", 0x44C0, 2, false, 1, 0, 0, 65535, {0x03EC, 0}},
            {"since_hours", 0x44B7, 4, false, 0.0027778, 0, 0, 99999, {0x0408, 0}},
            {"since_fuel", 0x44BC, 2, false, 0.1, 0, 0, 9999, {0x03E8, 0}},
            {"soot_measured", 0x44B9, 2, false, 0.1, 0, 0, 2000, {0x0405, 0}},
            {"soot_model", 0x44C1, 2, false, 0.1, 0, 0, 2000, {0x03ED, 0}},
            {"regen_wanted", 0x44BB, 1, false, 1, 0, 0, 255, {0x0404, 0}},
            {"regen_locked", 0x44C2, 1, false, 1, 0, 0, 255, {0x03EE, 0}},
            {"catalyst_temp", 0x44F2, 2, false, 0.031281, -50, -40, 1200, {0x041E, 0}},
            // the status byte of OBD PID 8B: bit 0 is set while a regeneration runs
            {"regen_status", 0x5372, 1, false, 1, 0, 0, 255, {0, 0}},
            // engine: oil pressures in tenths of a bar
            {"rpm", 0x427F, 2, false, 0.09155413, 0, 0, 8000, {0, 0}},
            {"coolant", 0x461B, 2, false, 0.01, -100, -40, 200, {0, 0}},
            {"fuel_temp", 0x4459, 2, false, 0.01, -50, -40, 150, {0, 0}},
            {"oil_pressure", 0x42BC, 2, false, 0.01, 0, 0, 120, {0, 0}},
            {"oil_target", 0x42BA, 2, false, 0.01, 0, 0, 120, {0, 0}},
            {"oil_level", 0x452B, 2, false, 0.29296875, 0, 0, 200, {0, 0}},
            {"oil_temp", 0x4517, 2, false, 0.01, -100, -40, 200, {0, 0}},
            // turbo: absolute pressures in hPa, the turbine in thousands of rpm
            {"boost", 0x4841, 2, false, 0.15259022, 0, 0, 6000, {0, 0}},
            {"boost_target", 0x42C8, 2, false, 0.09155413, 0, 0, 6000, {0, 0}},
            {"turbo_speed", 0x4D67, 2, false, 0.003814755, 0, 0, 300, {0, 0}},
            {"air_mass", 0x47DC, 2, false, 0.1, 0, 0, 2000, {0, 0}},
            {"intake_temp", 0x4846, 2, false, 0.1, -273.14, -40, 150, {0, 0}},
            {"charge_temp", 0x4843, 2, false, 0.01, -100, -40, 250, {0, 0}},
            {"ambient", 0x4CF0, 2, false, 0.03051804, 0, 500, 1200, {0, 0}},
            // injection: quantity and flows in tenths, cylinder corrections in hundredths of a milligram;
            // the fuel flow has no value of its own, it follows from the speed and the quantity
            {"inj_quantity", 0x45D4, 2, false, 0.030517578, -1000, -100, 1500, {0, 0}},
            {"fuel_flow", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            {"rail", 0x4748, 2, false, 0.04577707, 0, 0, 3000, {0, 0}},
            {"rail_target", 0x4715, 2, false, 0.04577707, 0, 0, 3000, {0, 0}},
            {"avg_consumption", 0x44D6, 2, false, 0.5, 0, 0, 500, {0, 0}},
            {"corr_1", 0x5591, 2, false, 0.30517578, -10000, -2000, 2000, {0, 0}},
            {"corr_2", 0x5592, 2, false, 0.30517578, -10000, -2000, 2000, {0, 0}},
            {"corr_3", 0x5593, 2, false, 0.30517578, -10000, -2000, 2000, {0, 0}},
            {"corr_4", 0x5594, 2, false, 0.30517578, -10000, -2000, 2000, {0, 0}},
            // cylinders 5 and 6: N57, asked only when the page is set to six
            {"corr_5", 0x5595, 2, false, 0.30517578, -10000, -2000, 2000, {0, 0}},
            {"corr_6", 0x5596, 2, false, 0.30517578, -10000, -2000, 2000, {0, 0}},
            // battery: voltages in tenths of a volt
            {"voltage", 0x428D, 2, false, 0.0025, 60, 0, 200, {0, 0}},
            {"voltage_dde", 0x4200, 2, false, 0.00389105, 0, 0, 200, {0, 0}},
            {"current", 0x4286, 2, false, 0.08, -200, -200, 1000, {0, 0}},
            {"battery_temp", 0x428C, 2, false, 0.00923705, -50, -40, 120, {0, 0}},
            {"alternator", 0x4290, 1, false, 1, 0, 0, 255, {0, 0}},
            {"outside_temp", 0x50A6, 2, false, 0.1, -273.14, -50, 70, {0, 0}},
            {"battery_soc", 0x43C2, 1, false, 1, -127, 0, 100, {0, 0}},
            // the four wheel blocks of the tyre pressure unit, pressures in tenths of a bar
            {"tyre_1", tyres(0xDCD5), kTyreBytes, false, 1, 0, 0, 45, {0, 0}},
            {"tyre_2", tyres(0xDCD6), kTyreBytes, false, 1, 0, 0, 45, {0, 0}},
            {"tyre_3", tyres(0xDCD7), kTyreBytes, false, 1, 0, 0, 45, {0, 0}},
            {"tyre_4", tyres(0xDCD8), kTyreBytes, false, 1, 0, 0, 45, {0, 0}},
            // the gearbox: one reply holds clutches A to E, so only the line of clutch A is asked
            {"fill_a", gears(0x413A), kClutchBytes, true, 1, 0, -32768, 32767, {0, 0}},
            {"fill_b", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            {"fill_c", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            {"fill_d", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            {"fill_e", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            {"rapid_a", gears(0x4140), kClutchBytes, true, 1, 0, -32768, 32767, {0, 0}},
            {"rapid_b", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            {"rapid_c", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            {"rapid_d", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            {"rapid_e", 0, 0, false, 1, 0, 0, 0, {0, 0}},
            // the light and footwell unit: whether the front interior light is on
            {"cabin_light", body(0xD57C), kLampBytes, false, 1, 0, 0, 1, {0, 0}},
            // service 19: the value is the number of codes
            {"faults", kReadFaults, 0, false, 1, 0, 0, 10000, {0, 0}}
        };
        for (unsigned i = 0; i < dpf::metric_count; ++i) at[i] = defaults[i];
    }

    // the value an identifier belongs to, for the log
    const char* label(unsigned did) const {
        for (unsigned i = 0; i < dpf::metric_count; ++i)
            for (unsigned n = 0; n < at[i].choices(); ++n)
                if (at[i].choice(n) == did) return at[i].name;
        return "";
    }

    dpf::mask_t readable() const {
        dpf::mask_t mask = 0;
        for (unsigned i = 0; i < dpf::metric_count; ++i)
            if (at[i].did) mask |= dpf::bit(i);
        return mask;
    }
};
}
#endif
