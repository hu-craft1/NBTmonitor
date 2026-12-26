// SPDX-License-Identifier: GPL-3.0-only
// the age and visit rules of the readings and the demand line for the diagnostic program
#include "apps/dpf/page/settings.hpp"
#include "apps/dpf/page/values.hpp"
#include <assert.h>
#include <stdlib.h>

using namespace dpf_page;

static void record(const char* path, uint64_t ms, int value) {
    dpf::Sample samples[dpf::metric_count];
    for (unsigned i = 0; i < dpf::metric_count; ++i) {
        samples[i].stamp_ms = i % 2 ? 0 : ms;
        samples[i].value = value + int(i);
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && !close(fd));
}

static void ages() {
    const char* path = "dpf-test-record";
    Values v;
    unlink(path);
    v.read(10000, path);
    assert(!v.link() && !v.has(dpf::soot));
    record(path, 9999, 5);
    v.read(10100, path);
    assert(!v.link());
    record(path, 10200, 5);
    v.read(10300, path);
    assert(v.link() && v.has(dpf::soot) && !v.has(dpf::ash) && v.value(dpf::since_km) == 7);
    v.read(18199, path);
    assert(v.has(dpf::soot));
    v.read(18200, path);
    assert(!v.link());
    record(path, 20000, 5);
    v.read(19000, path);
    assert(!v.link());
    record(path, 19000, -3);
    v.read(19500, path);
    assert(v.value(dpf::soot) == -3);
    unlink(path);
    v.read(19600, path);
    assert(!v.link());
    FILE* file = fopen(path, "w");
    fputs("garbage\n", file);
    fclose(file);
    v.read(19700, path);
    assert(!v.link());
    unlink(path);
}

// what was read shows at once when a page comes up, for a minute while nothing newer comes
static void recalls() {
    const char* path = "dpf-test-record";
    dpf::Sample last[dpf::metric_count];
    memset(last, 0, sizeof last);
    Values read, up, later, over;
    read.read(10000, path);
    record(path, 10200, 5);
    read.read(10300, path);
    read.recall(last, 10300, 10000);
    unlink(path);
    up.recall(last, 500000, 0);
    assert(up.value(dpf::soot) == 5 && !up.has(dpf::ash) && !up.has(dpf::regen_wanted) && !up.link());
    later.recall(last, 500000 + hold_ms - 1, 500000);
    over.recall(last, 500000 + hold_ms, 500000);
    assert(later.has(dpf::soot) && !over.has(dpf::soot) && over.has(dpf::tyre_fl));
    // the cabin light is only ever the present one
    last[dpf::cabin_light].stamp_ms = 10200;
    Values dark;
    dark.recall(last, 500000, 0);
    assert(!dark.has(dpf::cabin_light));
}

static void demands() {
    const char* path = "dpf-test-demand";
    char line[64];
    unlink(path);
    Values().demand(5000, filter_page, monitor, path);
    FILE* file = fopen(path, "r");
    assert(file && fgets(line, sizeof line, file));
    fclose(file);
    uint64_t ms;
    dpf::mask_t mask;
    assert(dpf::parse_demand(line, ms, mask) && ms == 5000 && mask == wanted_metrics(filter_page, monitor));
    Values().demand(5100, filter_page, statistics, path);
    file = fopen(path, "r");
    assert(file && fgets(line, sizeof line, file));
    fclose(file);
    assert(dpf::parse_demand(line, ms, mask) && ms == 5100 && mask == wanted_metrics(filter_page, statistics));
    assert(access("dpf-test-demand.new", F_OK) != 0);
    const dpf::mask_t first = wanted_metrics(filter_page, monitor), second = wanted_metrics(filter_page, statistics);
    assert((first | second) == dpf::dpf_metrics && (first & second & dpf::bit(dpf::filter_temp)));
    const dpf::mask_t welcome = wanted_metrics(welcome_page, monitor);
    assert(welcome == (first | dpf::tyre_metrics | dpf::bit(dpf::cabin_light)));
    assert(wanted_metrics(faults_page, monitor) == dpf::bit(dpf::fault_count));
    dpf::mask_t every = first | second | welcome;
    for (unsigned page = engine_page; page < page_count; ++page) {
        assert(!(wanted_metrics(page, monitor) & dpf::dpf_metrics));
        every |= wanted_metrics(page, monitor, 6);
    }
    // cylinders five and six are asked only of an engine set to six
    const dpf::mask_t high = dpf::bit(dpf::corr_5) | dpf::bit(dpf::corr_6);
    assert(!(wanted_metrics(injection_page, monitor) & high));
    assert(wanted_metrics(injection_page, monitor, 6) == (wanted_metrics(injection_page, monitor) | high));
    assert(every == dpf::all_metrics);
    Values().demand(5200, battery_page, monitor, path);
    file = fopen(path, "r");
    assert(file && fgets(line, sizeof line, file));
    fclose(file);
    assert(dpf::parse_demand(line, ms, mask) && mask == wanted_metrics(battery_page, monitor));
    Values().demand(5300, injection_page, monitor, path, 6);
    file = fopen(path, "r");
    assert(file && fgets(line, sizeof line, file));
    fclose(file);
    assert(dpf::parse_demand(line, ms, mask) && mask == wanted_metrics(injection_page, monitor, 6));
    unlink(path);
}

static void files() {
    const char* path = "dpf-test-animations";
    unlink(path);
    assert(load_cylinders(path) == 4 && load_animations(path));
    assert(save_animations(path, false) && !load_animations(path));
    assert(save_animations(path, true) && load_animations(path));
    FILE* file = fopen(path, "w");
    assert(file && fputs("6\n", file) >= 0 && !fclose(file));
    assert(load_cylinders(path) == 6);
    assert((file = fopen(path, "w")) && fputs("68\n", file) >= 0 && !fclose(file));
    assert(load_cylinders(path) == 4 && load_animations(path) && !save_animations("missing/animations", false));
    assert(access("dpf-test-animations.tmp", F_OK) != 0);
    unlink(path);
}

int main() {
    files();
    ages();
    recalls();
    demands();
    puts("DPF values passed");
}
