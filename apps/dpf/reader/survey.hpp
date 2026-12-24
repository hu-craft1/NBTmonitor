// SPDX-License-Identifier: GPL-3.0-only
// every value the pages show and a few they do not: each is read once, between those of the page, and only logged
#ifndef APPS_DPF_READER_SURVEY_HPP
#define APPS_DPF_READER_SURVEY_HPP
#include "apps/dpf/reader/wake.hpp"

namespace dpf_reader {
static const unsigned kSurvey[] = {
    // filter: soot, ash, distance, temperature before it, pressure difference, distance between regenerations
    0x44BE, 0x44BD, 0x44BF, 0x44EF, 0x44F8, 0x44C7,
    // regenerations: count, interrupted, hours and fuel since, soot measured and modelled, request, lock, state
    0x44B8, 0x44C0, 0x44B7, 0x44BC, 0x44B9, 0x44C1, 0x44BB, 0x44C2, 0x44F2, 0x5372,
    // engine: speed, coolant, oil temperature twice, oil pressure and its set point, oil level, fuel temperature
    0x427F, 0x461B, 0x4517, 0x4566, 0x42BC, 0x42BA, 0x4564, 0x4459,
    // air: boost and its set point, air mass, intake and charge air temperature twice, turbo speed, ambient
    0x4841, 0x42C8, 0x47DC, 0x4846, 0x47F1, 0x47EE, 0x4D67, 0x4CF0, 0x50A6,
    // injection: rail pressure and set point, quantity, correction of cylinders 1 to 4, fuel flow twice
    0x4748, 0x4715, 0x45D4, 0x5570, 0x5571, 0x5572, 0x5573, 0x482D, 0x4456,
    // battery and alternator: voltage twice, current, temperature, charge, alternator current
    0x4200, 0x428D, 0x4286, 0x428C, 0x43C2, 0x4290,
    // exhaust: AdBlue amount and range, temperature before the catalyst, consumption since the filter was new
    0x4693, 0x4692, 0x4346, 0x44D6,
    // the fault codes; the tyre pressure unit at 0x20 and the stability control at 0x29: session, wheel blocks
    kReadFaults, 0x2000F186, 0x2000DCD9, 0x2000DCD5, 0x2000DCD6, 0x2000DCD7, 0x2000DCD8,
    0x2900F186, 0x2900DCD5,
    // the gearbox at 0x18: fill pressures and rapid fill times of clutches A to E, oil temperature
    0x1800413A, 0x18004140, 0x1800DA12};
enum { kSurveys = sizeof kSurvey / sizeof *kSurvey };
}
#endif
