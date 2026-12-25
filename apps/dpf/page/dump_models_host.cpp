// SPDX-License-Identifier: GPL-3.0-only
// prints the image of every model and every text for the design figures, for the previews and the panel test
#include "apps/dpf/page/models.hpp"
#include "apps/dpf/page/texts.hpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace dpf_page;

// the figures of a car for the design pictures
static void record(Values& values, const char* scene, const char* soot, const char* regen) {
    int figures[dpf::metric_count] = {
        284, 7, 143, 245, 6, 521, 8, 0, 90, 154, 141, 284, 0, 0, 231, 0,
        1850, 88, 41, 32, 31, 42, 92,                       // engine
        2453, 2503, 112, 318, 24, 38, 1003,                 // turbo
        184, 42, 942, 950, 65, 35, -80, 12, 33, -15, 22,    // injection
        144, 143, 6, 18, 32, -3, 82,                        // battery
        24, 24, 26, 24,                                     // tyres
        30, 168, 40, -17, 114, 75, 83, 44, 36, 21,          // gearbox: fill pressures, rapid fill times
        0, 4};                                              // cabin light, fault codes
    if (soot) figures[dpf::soot] = atoi(soot);
    if (regen) figures[dpf::regen_status] = atoi(regen);
    if (!strcmp(scene, "low")) figures[dpf::tyre_rl] = 19;
    if (!strcmp(scene, "locked")) figures[dpf::regen_locked] = 1;
    dpf::Sample samples[dpf::metric_count];
    for (unsigned i = 0; i < dpf::metric_count; ++i) {
        samples[i].stamp_ms = 2000;
        samples[i].value = figures[i];
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const char* path = "dpf-dump-record";
    FILE* file = fopen(path, "w");
    assert(size > 0 && file && fwrite(line, 1, size, file) == size_t(size) && !fclose(file));
    values.read(1000, path);
    values.read(2100, path);
    remove(path);
}

static unsigned page_of(const char* scene) {
    static const char* const names[] = {"monitor", "statistics", "running", "locked", "engine", "turbo",
                                        "injection", "injection-six", "battery", "faults", "clear", "clearing",
                                        "gearbox"};
    static const unsigned pages[] = {filter_page, filter_page, filter_page, filter_page, engine_page,
                                     turbo_page, injection_page, injection_page, battery_page, faults_page,
                                     faults_page, faults_page, gearbox_page};
    for (unsigned i = 0; i < sizeof pages / sizeof *pages; ++i)
        if (!strcmp(scene, names[i])) return pages[i];
    return welcome_page;
}

static dpf::Faults example() {
    static const uint32_t codes[] = {0x24570009, 0x245B0008, 0x245E0008, 0x24650008};
    dpf::Faults faults;
    faults.stamp_ms = 2000;
    faults.count = 4;
    for (unsigned i = 0; i < 4; ++i) faults.code[i] = codes[i];
    return faults;
}

// usage: dump SCENE [soot in tenths of a gram [beat [regen]]], the scene being one of the names in page_of,
// or blank, welcome, lights, doors, dome, hood, boot, open or low
int main(int argc, char** argv) {
    assert(argc >= 2);
    const char* scene = argv[1];
    Values values;
    const char* regen = !strcmp(scene, "running") ? "1" : argc > 4 ? argv[4] : 0;
    if (strcmp(scene, "blank")) record(values, scene, argc > 2 ? argv[2] : 0, regen);
    Scene shown;
    shown.doors = !strcmp(scene, "doors") ? 5 : !strcmp(scene, "open") ? 15 : 0;
    shown.hood = !strcmp(scene, "hood") || !strcmp(scene, "open");
    shown.boot = !strcmp(scene, "boot") || !strcmp(scene, "open");
    shown.lights = !strcmp(scene, "lights") || !strcmp(scene, "open");
    shown.turns = !strcmp(scene, "hazard") ? 3 : 0;
    shown.cabin = !strcmp(scene, "dome");
    shown.cylinders = !strcmp(scene, "injection-six") ? 6 : 4;
    shown.dialog = !strcmp(scene, "clear") ? confirm_clear : !strcmp(scene, "clearing") ? clearing_codes :
                   no_dialog;
    const unsigned page = page_of(scene), beat = argc > 3 ? atoi(argv[3]) : 0;
    const Models models(values, page, !strcmp(scene, "statistics") ? statistics : monitor, beat, shown);
    for (unsigned model = backdrop; model <= last_slot; ++model) printf("%u %u\n", model, models.ids[model - backdrop]);
    Texts texts;
    const unsigned tab = !strcmp(scene, "statistics") ? statistics : monitor;
    if (strcmp(scene, "blank")) texts.compose(page, shown, example(), 0, values, tab);
    for (unsigned i = 0; i < Texts::count; ++i) printf("text %u %s\n", Texts::model(i), texts.at(i));
    return 0;
}
