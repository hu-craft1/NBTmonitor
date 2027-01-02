// SPDX-License-Identifier: GPL-3.0-only
// the fault table's and the gearbox's texts, the presses that clear the codes and the age of the reader's list
#include "apps/dpf/page/actions.hpp"
#include "apps/dpf/page/test_readings_host.hpp"
#include "apps/dpf/page/texts.hpp"
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

using namespace dpf_page;

static dpf::Faults list(unsigned count, uint64_t stamp) {
    dpf::Faults faults;
    faults.stamp_ms = stamp;
    faults.count = count;
    for (unsigned i = 0; i < count && i < dpf::max_faults; ++i) faults.code[i] = (0x245700u + i) << 8 | (i ? 8 : 9);
    return faults;
}

static void table() {
    Texts texts;
    Scene scene;
    texts.compose(faults_page, scene, list(2, 100), 0);
    assert(!strcmp(texts.at(entry_texts - entry_texts), "245700   DPF heavily loaded, high back pressure"));
    assert(!strcmp(texts.at(state_texts - entry_texts), "Active"));
    assert(!strcmp(texts.at(state_texts + 1 - entry_texts), "Stored"));
    assert(!texts.at(entry_texts + 2 - entry_texts)[0] && strstr(texts.at(count_text - entry_texts), "2 fault codes"));
    texts.compose(faults_page, scene, list(0, 100), 0);
    assert(!strcmp(texts.at(count_text - entry_texts), "No fault codes in the engine control unit"));
    // seven codes: the button again shows the last three, and then the first four
    texts.compose(faults_page, scene, list(7, 100), 1);
    assert(!strncmp(texts.at(entry_texts - entry_texts), "245704   ", 9));
    assert(texts.at(entry_texts + 2 - entry_texts)[0] && !texts.at(entry_texts + 3 - entry_texts)[0]);
    assert(strstr(texts.at(count_text - entry_texts), "page 2 of 2"));
    texts.compose(faults_page, scene, list(7, 100), 2);
    assert(!strncmp(texts.at(entry_texts - entry_texts), "245700   ", 9));
    scene.dialog = confirm_clear;
    texts.compose(faults_page, scene, list(2, 100), 0);
    assert(!texts.at(entry_texts - entry_texts)[0] && !texts.at(count_text - entry_texts)[0]);
    assert(!strcmp(fault_name(0x999999), "No short text for this code"));
}

// the gearbox page writes a dash until a figure is read, and keeps the sign of a pressure
static void gearbox() {
    Texts texts;
    texts.compose(gearbox_page, Scene(), dpf::Faults(), 0);
    assert(!strcmp(texts.at(clutch_texts - entry_texts), "    --"));
    assert(!strcmp(texts.at(clutch_texts + 9 - entry_texts), "  --") && !texts.at(count_text - entry_texts)[0]);
    const int figures[][2] = {{dpf::fill_a, -159}, {dpf::fill_b, 30}, {dpf::rapid_a, 39}};
    texts.compose(gearbox_page, Scene(), dpf::Faults(), 0, history(figures, 3));
    assert(!strcmp(texts.at(clutch_texts - entry_texts), "-159"));
    assert(!strcmp(texts.at(clutch_texts + 1 - entry_texts), "    30"));
    assert(!strcmp(texts.at(clutch_texts + 5 - entry_texts), "  39"));
}

// the Statistics tab's six rows, with dashes for what the control unit does not give
static void statisticsRows() {
    Texts texts;
    texts.compose(filter_page, Scene(), dpf::Faults(), 0, Values(), statistics);
    const unsigned first = stat_texts - entry_texts;
    assert(!strcmp(texts.at(first), "--") && !strcmp(texts.at(first + 1), "--"));
    assert(!strcmp(texts.at(first + 2), "-- h  |  -- l") && !strcmp(texts.at(first + 3), "-- g  /  -- g"));
    assert(!strcmp(texts.at(first + 4), "--  /  --") && !strcmp(texts.at(first + 5), "-- / --  |  --"));
    const int figures[][2] = {{dpf::regen_count, 1234}, {dpf::interrupted, 32768}, {dpf::since_hours, 90},
                              {dpf::since_fuel, 154}, {dpf::soot_measured, 141}, {dpf::soot_model, 5},
                              {dpf::regen_wanted, 0}, {dpf::regen_locked, 1}, {dpf::filter_temp, 245},
                              {dpf::catalyst_temp, -7}};
    texts.compose(filter_page, Scene(), dpf::Faults(), 0, history(figures, 10), statistics);
    assert(!strcmp(texts.at(first), "1234") && !strcmp(texts.at(first + 1), "yes"));
    assert(!strcmp(texts.at(first + 2), "9.0 h  |  15.4 l") && !strcmp(texts.at(first + 3), "14.1 g  /  0.5 g"));
    assert(!strcmp(texts.at(first + 4), "no  /  yes") && !strcmp(texts.at(first + 5), "245 / -7  |  MOST"));
    texts.compose(filter_page, Scene(), dpf::Faults(), 0, history(figures, 10), monitor);
    assert(!texts.at(first)[0] && !texts.at(first + 5)[0]);
    const char* line = texts.at(count_text - entry_texts);  // the filter's life: no km done when unsaid or 0
    assert(strstr(line, "Filter: -- km left") && !strstr(line, "done"));
    int life[][2] = {{dpf::life_left, 180000}, {dpf::since_change, 60000}};
    texts.compose(filter_page, Scene(), dpf::Faults(), 0, history(life, 2), monitor);
    assert(strstr(texts.at(count_text - entry_texts), "Filter: 180000 km left  |  60000 km done"));
    life[1][1] = 0, texts.compose(filter_page, Scene(), dpf::Faults(), 0, history(life, 2), monitor);
    assert(strstr(line, "Filter: 180000 km left") && !strstr(line, "done"));
}

// the first press turns the button into the bin, the second asks, and only a later one sends the request
static void presses() {
    const char* path = "dpf-test-clear";
    Actions actions;
    actions.press();
    actions.step(1000, list(3, 900), path);
    assert(actions.armed() && actions.dialog() == no_dialog);
    actions.press();
    actions.step(2000, list(3, 1900), path);
    assert(actions.dialog() == confirm_clear && access(path, F_OK) != 0);
    // a press right after the question does not count, and an unanswered question lapses
    actions.press();
    actions.step(2000 + guard_ms - 1, list(3, 1900), path);
    assert(actions.dialog() == confirm_clear && access(path, F_OK) != 0);
    actions.step(2000 + confirm_ms, list(3, 9900), path);
    assert(actions.dialog() == no_dialog && !actions.armed() && access(path, F_OK) != 0);
    // without codes there is nothing to ask
    actions.press();
    actions.step(11000, list(0, 10900), path);
    actions.press();
    actions.step(11100, list(0, 10900), path);
    assert(actions.dialog() == no_dialog && !actions.armed());
    actions.press();
    actions.step(12000, list(3, 11900), path);
    actions.press();
    actions.step(13000, list(3, 12900), path);
    actions.press();
    actions.step(13000 + guard_ms, list(3, 14900), path);
    assert(actions.dialog() == clearing_codes && !actions.armed() && access(path, F_OK) == 0);
    FILE* file = fopen(path, "r");
    char line[32];
    uint64_t ms;
    assert(file && fgets(line, sizeof line, file) && dpf::parse_clear(line, ms) && ms == 15000 && !fclose(file));
    actions.press();
    assert(!actions.armed());
    actions.step(16000, list(0, 15500), path);
    assert(actions.dialog() == no_dialog);
    unlink(path);
    // leaving the page forgets the bin and the question
    actions.press();
    actions.cancel();
    assert(!actions.armed());
}

// a list counts when the reader wrote it during this visit and not long ago
static void published() {
    const char* path = "dpf-test-faults";
    char line[dpf::faults_bytes];
    const int size = dpf::format_faults(line, sizeof line, list(2, 5000));
    const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && !close(fd));
    assert(read_faults(4000, 6000, path).count == 2);
    assert(!read_faults(5001, 6000, path).stamp_ms && !read_faults(4000, 5000 + faults_age_ms, path).stamp_ms);
    unlink(path);
    assert(!read_faults(4000, 6000, path).stamp_ms);
}

int main() {
    char dir[] = "dpf-screens-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    table();
    statisticsRows();
    gearbox();
    presses();
    published();
    puts("DPF texts and presses passed");
}
