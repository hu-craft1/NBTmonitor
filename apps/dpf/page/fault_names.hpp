// SPDX-License-Identifier: GPL-3.0-only
// the engine's fault codes by name: from the list the build found in local/, else from the short built-in ones
#ifndef APPS_DPF_PAGE_FAULT_NAMES_HPP
#define APPS_DPF_PAGE_FAULT_NAMES_HPP

namespace dpf_page {
struct FaultName {
    unsigned long code;  // the three bytes of a code as the unit sends them
    const char* text;
};
static const FaultName fault_names[] = {
    {0x240400, "EGR control: too little air mass"}, {0x240500, "EGR control: too much air mass"},
    {0x244800, "DPF: limited remaining range"}, {0x244900, "DPF: filter past its maximum mileage"},
    {0x244A00, "Low pressure turbo: boost too low"}, {0x244B00, "Low pressure turbo: boost too high"},
    {0x244C00, "Boost pressure too low"}, {0x244D00, "Boost pressure too high"},
    {0x245000, "DPF: ash volume over the maximum"}, {0x245300, "DPF pressure sensor hose off or leaking"},
    {0x245400, "DPF: pressure difference too low"}, {0x245500, "DPF: low pressure after regeneration"},
    {0x245600, "DPF: load regeneration was activated"}, {0x245700, "DPF heavily loaded, high back pressure"},
    {0x245800, "DPF: back pressure over the maximum"}, {0x245B00, "DPF: regeneration took too long"},
    {0x245C00, "DPF clogged: flow resistance too high"}, {0x245D00, "DPF missing or damaged (flow too low)"},
    {0x245E00, "DPF soot: models differ, too high"}, {0x245F00, "DPF soot: models differ, too low"},
    {0x246000, "DPF: calculated soot mass too high"}, {0x246100, "Back pressure after turbine implausible"},
    {0x246200, "Exhaust temp. before catalyst too high"}, {0x246300, "Too hot before catalyst in regeneration"},
    {0x246400, "Temperature before catalyst implausible"}, {0x246500, "Exhaust temp. before DPF too high"},
    {0x246600, "Too hot before DPF during regeneration"}, {0x246700, "Temperature before DPF implausible"},
    {0x246800, "DPF can still be regenerated"}, {0x246900, "DPF can no longer be regenerated"},
    {0x246A00, "DPF: regenerations too frequent"}, {0x246F00, "Rail pressure valve setting implausible"},
    {0x247000, "Rail pressure under the minimum"}, {0x247100, "Rail pressure over the maximum"},
    {0x247500, "Rail pressure too low"}, {0x247700, "Rail pressure too high"},
    {0x247900, "Rail pressure under the minimum"}, {0x247A00, "Rail pressure over the maximum"},
    {0x248500, "Rail pressure too low"}, {0x24BB00, "Injector 1: correction too high"},
    {0x24BC00, "Injector 5: correction too high"}, {0x24BD00, "Injector 3: correction too high"},
    {0x24BE00, "Injector 6: correction too high"}, {0x24BF00, "Injector 2: correction too high"},
    {0x24C000, "Injector 4: correction too high"}, {0x24C100, "Injector 1: correction too low"},
    {0x24C300, "Injector 3: correction too low"}, {0x24C400, "Injector 4: correction too low"},
    {0x24C500, "Injector 2: correction too low"}, {0x24CE00, "Air mass sensor reads too much"},
    {0x24CF00, "Air mass sensor reads too little"}, {0x250100, "Fuel metering valve: open circuit"},
    {0x250500, "Rail pressure control valve: open circuit"}, {0x251300, "Throttle actuator: open circuit"},
    {0x253400, "Swirl flap actuator: position off"}, {0x253600, "Swirl flap actuator: position off"},
    {0x255200, "Coolant temp. sensor: reading too high"}, {0x255300, "Coolant temp. sensor: reading too low"},
    {0x255400, "Coolant temp. sensor: open or short"}, {0x255500, "Coolant temp. sensor: short to ground"},
    {0x255B00, "EGR valve: position off"}, {0x255C00, "EGR valve: position off"},
    {0x255D00, "EGR valve: open circuit"}, {0x259E00, "Fuel temperature sensor: open or short"},
    {0x25C600, "DPF pressure sensor hoses swapped"}, {0x25CB00, "Oil pressure sensor: short to plus"},
    {0x25CC00, "Oil pressure sensor: short to ground"}, {0x25DA00, "DPF pressure sensor: short to plus"},
    {0x25E200, "DPF pressure sensor: open or earthed"}, {0x25EC00, "DPF pressure hoses off or blocked"},
    {0x267800, "Injector 1: electrical fault"}, {0x267A00, "Injector 3: electrical fault"},
    {0x267C00, "Injector 2: electrical fault"}, {0x267D00, "Injector 4: electrical fault"},
    {0x26F400, "NOx reduction: efficiency too low"}, {0x272000, "AdBlue: no restart after this range"},
    {0x272900, "Coolant stays cold (check thermostat)"}, {0x272A00, "Coolant temperature always too high"},
    {0x273B00, "Camshaft sensor: wrong signal"}, {0x273C00, "Camshaft sensor: no signal"},
    {0x273E00, "Crankshaft sensor: wrong signal"}, {0x273F00, "Crankshaft sensor: no signal"},
    {0x27F000, "Charge air hose off"}, {0x27F100, "Charge air hose off"},
    {0x29EA00, "Charge air cooler: efficiency too low"}, {0x29EB00, "EGR cooler or its bypass flap faulty"},
    {0x2B7300, "Oil pump: pressure too high (mech.)"}, {0x2B7400, "Oil pump: pressure too low (mech.)"},
    {0x2C4E00, "NOx system fault or bad AdBlue"}, {0x2C9000, "Fuel metering unit stuck open"},
    {0x2D0500, "Glow plug 1: open circuit"}, {0x2D0600, "Glow plug 2: open circuit"},
    {0x2D0700, "Glow plug 3: open circuit"}, {0x2D0800, "Glow plug 4: open circuit"},
    {0x2D0900, "Glow plug 5: open circuit"}, {0x2D0A00, "Glow plug 6: open circuit"},
    {0x2D1700, "Glow plug 1: short to ground"}, {0x2D1800, "Glow plug 2: short to ground"},
    {0x2D1900, "Glow plug 3: short to ground"}, {0x2D1A00, "Glow plug 4: short to ground"},
    {0x2D1B00, "Glow plug 5: short to ground"}, {0x2D1C00, "Glow plug 6: short to ground"},
    {0x2E4100, "Glow plug relay: open circuit"}, {0x2F5300, "AdBlue quality is poor"},
    {0x338C00, "SCR catalyst: efficiency too low"}
};

#ifdef DPF_FAULT_TEXTS
#include "apps/dpf/page/fault_texts.inc"  // written by the build

// the list's name of a code, 0 without one; its table is sorted by code
inline const char* listed_name(unsigned long code) {
    unsigned low = 0, high = sizeof fault_texts / sizeof *fault_texts;
    while (low < high) {
        const unsigned middle = (low + high) / 2;
        if (fault_texts[middle].code == code) return fault_texts[middle].text;
        if (fault_texts[middle].code < code) low = middle + 1;
        else high = middle;
    }
    return 0;
}
#endif

inline const char* fault_name(unsigned long code) {
#ifdef DPF_FAULT_TEXTS
    if (const char* found = listed_name(code)) return found;
#endif
    for (unsigned i = 0; i < sizeof fault_names / sizeof *fault_names; ++i)
        if (fault_names[i].code == code) return fault_names[i].text;
    return "No short text for this code";
}
}
#endif
