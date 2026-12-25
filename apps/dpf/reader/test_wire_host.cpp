// SPDX-License-Identifier: GPL-3.0-only
// deterministic tests of the identifier table, the reply decoding and the record lines
#include "apps/dpf/reader/profile.hpp"
#include "apps/dpf/reader/wire.hpp"
#include <assert.h>

namespace {
using namespace dpf_reader;

std::vector<uint8_t> reply(unsigned did, unsigned width, unsigned long raw) {
    const uint8_t head[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, uint8_t(3 + width), 0x62, uint8_t(did >> 8),
                            uint8_t(did)};
    std::vector<uint8_t> frame(head, head + sizeof head);
    for (unsigned i = width; i > 0; --i) frame.push_back(uint8_t(raw >> (8 * (i - 1))));
    return frame;
}

int value(const Table& table, unsigned metric, unsigned long raw, Result expected = kValue) {
    const Spec& spec = table.at[metric];
    const std::vector<uint8_t> frame = reply(spec.did, spec.width, raw);
    Reading out;
    assert(decode(spec, &frame[0], frame.size(), out) == expected);
    return out.value;
}

void testDefaults() {
    Table table;
    assert(value(table, dpf::soot, 1861) == 284 && value(table, dpf::ash, 46) == 7);
    assert(value(table, dpf::since_km, 143000) == 143 && value(table, dpf::filter_temp, 9430) == 245);
    assert(value(table, dpf::pressure_diff, 21977) == 6 && value(table, dpf::pressure_diff, 21000) == -39);
    assert(value(table, dpf::since_hours, 32400) == 90 && value(table, dpf::since_fuel, 154) == 15);
    assert(value(table, dpf::soot_measured, 1410) == 141 && value(table, dpf::soot_model, 2840) == 284);
    assert(value(table, dpf::regen_count, 8) == 8 && value(table, dpf::regen_wanted, 1) == 1);
    assert(value(table, dpf::filter_temp, 0xFFFF, kRange) > table.at[dpf::filter_temp].high);
    assert(value(table, dpf::soot, 0xFFFF, kRange) > 2000);
    assert(table.readable() == (dpf::all_metrics & ~(kFollowers | kDerived)));
}

void testFrames() {
    Table table;
    const Spec& spec = table.at[dpf::filter_temp];
    const std::vector<uint8_t> good = reply(spec.did, spec.width, 9430);
    Reading out;
    for (size_t i = 0; i < good.size(); ++i) assert(decode(spec, &good[0], i, out) == kBad);
    for (size_t i = 0; i < good.size(); ++i) {
        std::vector<uint8_t> bad = good;
        bad[i] ^= 0x80;
        if (i != good.size() - 1 && i != good.size() - 2) assert(decode(spec, &bad[0], bad.size(), out) == kBad);
    }
    const uint8_t pending[] = {0xF0, 0x63, 0x7F, 0x31, 0x78}, refused[] = {0xF0, 0x63, 0x7F, 0x31, 0x22};
    const uint8_t denied[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x22, 0x31};
    assert(decode(spec, pending, sizeof pending, out) == kPending && out.nrc == 0x78);
    assert(decode(spec, refused, sizeof refused, out) == kRefused && out.nrc == 0x22);
    assert(decode(spec, denied, sizeof denied, out) == kDenied && out.nrc == 0x31);
    Spec off = spec;
    off.did = 0;
    assert(decode(off, &good[0], good.size(), out) == kBad);
    const std::vector<uint8_t> wrong = reply(spec.did + 1, spec.width, 9430);
    assert(decode(spec, &wrong[0], wrong.size(), out) == kBad);
    const std::vector<uint8_t> request44 = request(0x44EF);
    assert(request44.size() == 12 && request44[9] == 0x22 && be16(&request44[10]) == 0x44EF);
}

void testSigned() {
    Spec spec = {"x", 0x1234, 2, true, 0.5, 0, -100, 100, {0, 0}};
    Reading out;
    std::vector<uint8_t> frame = reply(0x1234, 2, 0xFFF6);
    assert(decode(spec, &frame[0], frame.size(), out) == kValue && out.value == -5 && out.raw == 0xFFF6);
    spec.is_signed = false;
    assert(decode(spec, &frame[0], frame.size(), out) == kRange);
}

void testTable() {
    Table table;
    const char* path = "test-dids.cfg";
    const char* texts[] = {
        "# comment\nsoot 44BE 2 0 0.15259 0\nash off\n\n",
        "soot 44BE 2 0 0.15259\n", "soot 44BE 3 0 1 0\n", "soot 0 2 0 1 0\n", "bogus 44BE 2 0 1 0\n",
        "soot 44BE 2 0 1 0\nsoot 44BE 2 0 1 0\n", "soot 44BE 2 2 1 0\n", "soot 44BE 2 0 0 0\n",
        "soot 44BE 2 0 1 0 1\n", "soot 44BE 2 0 nan 0\n", "soot 44BE 22 0 1 0\n", "soot GGGG 2 0 1 0\n"};
    for (unsigned i = 0; i < sizeof texts / sizeof *texts; ++i) {
        FILE* file = fopen(path, "w");
        fputs(texts[i], file);
        fclose(file);
        Table loaded;
        assert(load_table(path, loaded) == (i == 0));
        if (i == 0) assert(!loaded.at[dpf::ash].did && loaded.at[dpf::soot].did == 0x44BE);
        if (i) assert(loaded.at[dpf::ash].did == 0x44BD);
    }
    remove(path);
    assert(load_table("missing-dids.cfg", table) && table.readable() == (dpf::all_metrics & ~(kFollowers | kDerived)));
}

void testRecords() {
    dpf::Sample samples[dpf::metric_count], back[dpf::metric_count];
    char line[dpf::record_bytes];
    memset(samples, 0, sizeof samples);
    for (unsigned i = 0; i < dpf::metric_count; ++i) { samples[i].stamp_ms = 1000 + i; samples[i].value = int(i) - 3; }
    assert(dpf::format_record(line, sizeof line, samples) > 0 && !strncmp(line, "D1 1000 -3 1001 -2 ", 19));
    assert(dpf::parse_record(line, back));
    for (unsigned i = 0; i < dpf::metric_count; ++i)
        assert(back[i].stamp_ms == samples[i].stamp_ms && back[i].value == samples[i].value);
    assert(dpf::format_record(line, 20, samples) < 0);
    const char* bad[] = {"D2 1 1\n", "D1 1 1", "D1 01 1 ", "D1 1 +1 ", "D1 1  1 ", ""};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) assert(!dpf::parse_record(bad[i], back));
    uint64_t ms;
    dpf::mask_t mask;
    assert(dpf::parse_demand("D1 1500 32767\n", ms, mask) && ms == 1500 && mask == 32767);
    // all 64 bits are metrics, so the largest number a mask holds is all of them
    assert(dpf::parse_demand("D1 5 18446744073709551615\n", ms, mask) && mask == dpf::all_metrics);
    const char* worse[] = {"D1 0 1\n", "D1 5 0\n", "D1 5 18446744073709551616\n", "D1 5 1", "D1 5 01\n",
                           "D1 5 1\n ", "S2 5 1\n"};
    for (unsigned i = 0; i < sizeof worse / sizeof *worse; ++i) assert(!dpf::parse_demand(worse[i], ms, mask));
}
}

int main() {
    testDefaults();
    testFrames();
    testSigned();
    testTable();
    testRecords();
    puts("DPF reader wire checks passed");
}
