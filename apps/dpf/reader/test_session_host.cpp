// SPDX-License-Identifier: GPL-3.0-only
// deterministic tests of the read session and the tunnel route without DSI
#include "apps/dpf/reader/route.hpp"
#include "apps/dpf/reader/test_session_host.hpp"
#include <string>

namespace {
using namespace session_test;

void testRound() {
    Table table = direct();
    Session s(table);
    Samples out;
    char line[dpf::record_bytes];
    for (unsigned i = 0; i < dpf::metric_count; ++i) {
        if (!asked(i)) continue;
        const long long time = turn(i);
        assert(s.queue(all, time) && s.metric() == i && s.begin(all, time));
        assert(!s.queue(all, time) && !s.begin(all, time));
        const std::vector<uint8_t> frame = reply(table.at[i], plausible(i));
        s.receive(&frame[0], frame.size(), time + 30);
        assert(!s.take(out, time + 40));
        s.sent(true, time + 45);
        assert(s.take(out, time + 50) && out.at[i].stamp_ms == uint64_t(time + 30));
        assert(!s.queue(all, time + 150) && s.status() == kOk);
    }
    assert(s.metric() == 0 && s.queue(all, 1000 * (dpf::metric_count + 4)));  // the fault codes rest longer
    assert(out.format(line, sizeof line) > 0 && !strncmp(line, "D1 1030 ", 8));
    dpf::Sample back[dpf::metric_count];
    assert(dpf::parse_record(line, back) && back[0].value == 458);
}

// a table that asks one identifier per value
Table single() {
    Table table = direct();
    for (unsigned i = 0; i < dpf::metric_count; ++i) table.at[i].spare[0] = table.at[i].spare[1] = 0;
    return table;
}

void testSkips() {
    const Table table = single();
    Session s(table);
    Samples out;
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 1000) && out.at[dpf::soot].stamp_ms);
    std::vector<uint8_t> bad(denied, denied + sizeof denied);
    assert(read(s, out, bad, 2000) && !out.at[dpf::ash].stamp_ms && s.event().error);
    assert(s.status() == kOk && s.event().nrc == 0x31);
    for (unsigned i = 2; i < dpf::metric_count; ++i)
        if (asked(i)) assert(read(s, out, reply(table.at[i], plausible(i)), turn(i)));
    assert(s.queue(all, 99000) && s.metric() == dpf::cabin_light);  // old by now, it goes ahead of its turn
    s.restrictTo(0);
    assert(!s.begin(all, 99000));
    Session ranged(table);
    assert(read(ranged, out, reply(table.at[dpf::soot], 0xFFFF), 5000) && !out.at[dpf::soot].stamp_ms);
    assert(ranged.event().error && ranged.status() == kOk);
    Session only_ash(table);
    assert(read(only_ash, out, reply(table.at[dpf::soot], 1861), 500) && !only_ash.queue(0, 1000));
    assert(only_ash.queue(dpf::bit(dpf::ash), 1000) && only_ash.metric() == dpf::ash);
    Table partial = direct();
    partial.at[dpf::soot].did = 0;
    Session off(partial);
    assert(!off.queue(dpf::bit(dpf::soot), 1000) && off.queue(all, 1000) && off.metric() == dpf::ash);
}

// an answer that cannot be used leaves the reading out and the session goes on; a failed send or link ends it
void testStops() {
    Table table = direct();
    const std::vector<uint8_t> soot = reply(table.at[dpf::soot], 1861), ash = reply(table.at[dpf::ash], 46);
    Session base(table);
    assert(base.queue(all, 1000) && base.begin(all, 1000));
    Session hu(base), timeout(base), blocked(base), twice(base), wait(base), failed(base), junk(base), other(base);
    Samples out;
    hu.receive(refused, sizeof refused, 1100);
    assert(hu.status() == kOk && std::string(hu.event().error) == "hu-nrc" && hu.event().nrc == 0x22);
    junk.receive(&soot[0], 6, 1100);
    assert(junk.status() == kOk && std::string(junk.event().error) == "bad-reply" && junk.event().size == 6);
    timeout.sent(true, 1010);
    assert(timeout.check(2999) && !timeout.event().error && timeout.check(3000));
    assert(std::string(timeout.event().error) == "timeout" && timeout.take(out, 3000));
    blocked.receive(&soot[0], soot.size(), 1100);
    assert(!blocked.take(out, 3000) && blocked.status() == kExchange);
    other.receive(&ash[0], ash.size(), 1100);
    assert(other.status() == kOk && !other.event().error);
    twice.receive(&soot[0], soot.size(), 1100);
    twice.receive(denied, sizeof denied, 1101);
    twice.sent(true, 1102);
    assert(twice.take(out, 1103) && out.at[dpf::soot].value == 284);
    wait.sent(true, 1099);
    wait.receive(pending, sizeof pending, 1100);
    wait.receive(pending, sizeof pending, 5900);
    assert(wait.check(5999) && !wait.event().error && wait.check(6000) && wait.event().error);
    failed.sent(false, 1050);
    assert(failed.status() == kLink && !failed.queue(all, 5000));
    Session bad(table);
    assert(!bad.queue(dpf::all_metrics + 1, 1000) && bad.status() == kLocal);
    base.restrictTo(0);
    base.sent(true, 1020);
    base.receive(&soot[0], soot.size(), 1111);
    Samples none;
    assert(!base.take(none, 1150) && !none.at[dpf::soot].stamp_ms && base.status() == kOk);
}

// an unusable answer keeps the last reading and slows the next read; five in a row end the session
void testErrors() {
    const Table table = single();
    const std::vector<uint8_t> hu(refused, refused + sizeof refused);
    Session s(table);
    Samples out;
    const unsigned soot = dpf::bit(dpf::soot);
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 1000, soot));
    assert(read(s, out, hu, 2000, soot) && out.at[dpf::soot].value == 284);
    Session soon(s);
    assert(!soon.queue(soot, 3050) && soon.queue(soot, 3051));
    for (unsigned i = 0; i < 3; ++i) {
        assert(read(s, out, hu, 5000 + 2000 * i, soot) && s.status() == kOk);
    }
    assert(!read(s, out, hu, 20000, soot) && s.status() == kExchange);
}

void testRoute() {
    unsigned target = 0;
    const uint8_t record[] = {1, 0, 0, 0, 4, 0x10, 0xF0, 6}, other[] = {1, 0, 0, 0, 5, 0x10, 0xF0, 6};
    const uint8_t two[] = {2, 0, 0, 0, 4, 0x10, 0xF0, 6, 5, 0x10, 0xF0, 6};
    assert(!registryTarget(two, sizeof two, target) && !target);
    assert(!registryTarget(record, 7, target) && !target);
    assert(registryTarget(record, sizeof record, target) && target == 0x1004);
    assert(!registryTarget(other, sizeof other, target));
    nbt::most::View m = {0, 2, 0, 0x2063, 0x1004, 6, 0xF0, 0x050, 0xC, 4, denied, sizeof denied, 0};
    assert(matches(m, target, 0x2063) && !matches(m, target, 0x2064) && !matches(m, 0x1005, 0x2063));
    m.op = 0;
    assert(!matches(m, target, 0x2063));
}
}

int main() {
    testRound();
    testSkips();
    testStops();
    testErrors();
    testRoute();
    puts("DPF reader session checks passed");
}
