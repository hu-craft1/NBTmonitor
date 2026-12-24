// SPDX-License-Identifier: GPL-3.0-only
// the engine unit's list: its requests, the bytes a B47 sent for the values of the pages, and what is done
#include "apps/dpf/reader/test_list_host.hpp"

namespace {
using namespace list_test;

// the frames are the ones the car answered: 2C 03 F302, 2C 01 F302 <did> 01 <size>, 22 F302
void testFrames() {
    const std::vector<uint8_t> empty = request(kEmptyList), add = request(kAddList | 0x461B, 2);
    assert(empty.size() == 13 && empty[8] == 4 && empty[9] == 0x2C && empty[10] == 3 && be16(&empty[11]) == 0xF302);
    assert(add.size() == 17 && add[8] == 8 && add[9] == 0x2C && add[10] == 1 && be16(&add[11]) == 0xF302);
    assert(be16(&add[13]) == 0x461B && add[15] == 1 && add[16] == 2);
    const std::vector<uint8_t> read = request(kListId);
    assert(read.size() == 12 && read[9] == 0x22 && be16(&read[10]) == 0xF302);
    const uint8_t done[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 4, 0x6C, 1, 0xF3, 2};
    assert(!late(kAddList | 0x461B, done, sizeof done) && late(kEmptyList, done, sizeof done));
    assert(late(0x44BE, done, sizeof done));
}

// the engine page: seven values in two lists, filled once, then each read over and over in one request
void testEngine() {
    Table table;
    Unit unit;
    Run run(table, unit);
    run.until(engine, 6);
    const dpf::Sample* at = run.out.at;
    assert(at[dpf::rpm].value == 778 && at[dpf::coolant].value == 97 && at[dpf::fuel_temp].value == 46);
    assert(at[dpf::oil_pressure].value == 13 && at[dpf::oil_target].value == 13);
    assert(at[dpf::oil_level].value == 83 && at[dpf::oil_temp].value == 84);
    assert(unit.empties == 2 && unit.adds == 7 && unit.reads == 6 && !unit.single_reads);
    assert(unit.defined[0].size() == 5 && unit.defined[1].size() == 2 && run.session.status() == kOk);
}

// the other pages, each with the bytes of the car: a new set of values fills the lists anew
void testPages() {
    Table table;
    Unit unit;
    Run run(table, unit);
    run.until(turbo, 2);
    const dpf::Sample* at = run.out.at;
    assert(at[dpf::boost].value == 1056 && at[dpf::boost_target].value == 1021 && at[dpf::turbo_speed].value == 38);
    assert(at[dpf::air_mass].value == 44 && at[dpf::intake_temp].value == 44);
    assert(at[dpf::charge_temp].value == 48 && at[dpf::ambient].value == 1008);
    run.until(injection, 2);
    assert(at[dpf::inj_quantity].value == 53 && at[dpf::rail].value == 315 && at[dpf::rail_target].value == 320);
    assert(at[dpf::avg_consumption].value == 18 && at[dpf::corr_1].value == -42 && at[dpf::corr_2].value == 38);
    assert(at[dpf::corr_3].value == -5 && at[dpf::corr_4].value == 5);
    assert(at[dpf::fuel_flow].value == 6);  // 0.6 l/h at idle, as the car's own consumption counter gave
    run.until(battery, 4);
    assert(at[dpf::voltage].value == 133 && at[dpf::voltage_dde].value == 131 && at[dpf::current].value == 0);
    assert(at[dpf::battery_temp].value == 17 && at[dpf::alternator].value == 27);
    assert(at[dpf::outside_temp].value == 9);
    // 43C2 was not in the car's log: the unit of this test refuses it, and the page shows the others
    assert(!at[dpf::battery_soc].stamp_ms && run.session.status() == kOk);
    assert(!unit.single_reads);
}

// a unit with one list, with room for fewer values, or keeping only the value added last: all values still come
void testSmaller() {
    const Unit plain;
    Unit units[3] = {plain, plain, plain};
    units[0].second = false;
    units[1].room = 3;
    units[2].appends = false;
    for (unsigned i = 0; i < 3; ++i) {
        Table table;
        Run run(table, units[i]);
        run.until(engine, 16);
        assert(run.out.at[dpf::rpm].value == 778 && run.out.at[dpf::coolant].value == 97);
        assert(run.out.at[dpf::oil_level].value == 83 && run.out.at[dpf::oil_temp].value == 84);
        assert(!units[i].single_reads && run.session.status() == kOk);
    }
}

// a unit without such lists, like an older one: every value by itself as before
void testNoList() {
    Table table;
    Unit unit;
    unit.lists = false;
    Run run(table, unit);
    run.until(engine, 1);
    assert(unit.single_reads >= 7 && run.out.at[dpf::rpm].value == 778 && run.session.status() == kOk);
}

// the unit forgets the list, as after the ignition: it is filled again
void testForgotten() {
    Table table;
    Unit unit;
    Run run(table, unit);
    run.until(engine, 2);
    unit.defined[0].clear();
    unit.defined[1].clear();
    run.until(engine, 2);
    assert(unit.empties == 4 && unit.adds == 14 && run.session.status() == kOk);
}

// the filter's page is read through the lists as well; a unit that refuses those in them is asked one by one
void testFilter() {
    Table table;
    Unit listing, single;
    single.filter_listed = false;
    Run one(table, listing), each(table, single);
    one.until(filter, 2);
    assert(one.out.at[dpf::soot].value == 284 && one.out.at[dpf::filter_temp].value == 245);
    assert(!listing.single_reads && listing.empties == 1);
    each.until(filter, 1);
    assert(each.out.at[dpf::soot].value == 284 && each.out.at[dpf::since_km].value == 143);
    assert(single.single_reads >= 4 && each.session.status() == kOk);
}

// a unit that refuses the filter's values until its extended session was asked for, as the car did at first
void testLocked() {
    Table table;
    Unit unit;
    unit.locked = true;
    Run run(table, unit);
    run.until(filter, 3);
    assert(!unit.locked && run.out.at[dpf::soot].value == 284 && run.session.status() == kOk);
    run.until(engine, 4);
    assert(run.out.at[dpf::rpm].value == 778);
}
}

int main() {
    testFrames();
    testEngine();
    testPages();
    testSmaller();
    testNoList();
    testForgotten();
    testFilter();
    testLocked();
    puts("DPF reader list checks passed");
}
