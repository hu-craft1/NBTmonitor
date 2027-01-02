// SPDX-License-Identifier: GPL-3.0-only
// the cabin light: what its reply says, its turns between the other values and its rest when unanswered
#include "apps/dpf/reader/test_session_host.hpp"
#include "apps/dpf/reader/diagnostics.hpp"

namespace {
using namespace session_test;

const dpf::mask_t light = dpf::bit(dpf::cabin_light), shown = dpf::tyre_metrics | light;

// reads the next value at the given time and says which one it was
unsigned next(Session& s, long long time, dpf::mask_t mask = shown) {
    Samples out;
    assert(s.queue(mask, time) && s.begin(mask, time));
    const unsigned metric = s.metric();
    const std::vector<uint8_t> frame = reply(s.spec(), plausible(metric));
    s.receive(&frame[0], frame.size(), time + 30);
    s.sent(true, time + 45);
    assert(s.take(out, time + 50));
    return metric;
}

// the body unit is asked at 72 for D57C, and the first of its two figures says on or off
void testReply() {
    const Spec spec = Table().at[dpf::cabin_light];
    const std::vector<uint8_t> ask = request(spec.did);
    assert(ask[6] == 0x72 && ask.size() == 12 && ask[9] == 0x22 && ask[10] == 0xD5 && ask[11] == 0x7C);
    const uint8_t data[][5] = {{1, 100}, {0, 0}, {0, 1, 0, 60}, {0, 0, 0, 60}, {1, 2, 3, 4, 5}};
    const unsigned sizes[] = {2, 2, 4, 4, 5};
    const Result results[] = {kValue, kValue, kValue, kValue, kShape};
    const int values[] = {1, 0, 1, 0, 0};
    for (unsigned i = 0; i < 5; ++i) {
        std::vector<uint8_t> uds;
        add(uds, 0x62D57C, 3);
        uds.insert(uds.end(), data[i], data[i] + sizes[i]);
        const std::vector<uint8_t> frame = wrap(spec.did, uds);
        Reading out;
        assert(decode(spec, &frame[0], frame.size(), out) == results[i]);
        assert(results[i] != kValue || out.value == values[i]);
    }
}

// once a second it goes ahead of its turn, and the others go on where they were
void testTurns() {
    Table table = direct();
    Session s(table);
    for (unsigned i = 0; i < 4; ++i) assert(next(s, 1000 + 200 * i) == dpf::tyre_fl + i);
    assert(next(s, 1800) == dpf::cabin_light);
    assert(next(s, 2000) == dpf::tyre_fl && next(s, 2200) == dpf::tyre_fr);
    assert(next(s, 2800) == dpf::cabin_light && next(s, 3000) == dpf::tyre_rl && next(s, 3200) == dpf::tyre_rr);
}

// two requests without an answer and it rests, while the tyres go on
void testSilent() {
    Table table = direct();
    Session s(table);
    Samples out;
    for (unsigned i = 0; i < 4; ++i) next(s, 1000 + 200 * i);
    for (unsigned i = 0; i < 2; ++i) {
        const long long time = 2000 + 3000 * i;
        assert(s.queue(shown, time) && s.begin(shown, time) && s.metric() == dpf::cabin_light);
        s.sent(true, time + 5);
        assert(s.check(time + kReplyMs) && s.take(out, time + kReplyMs) && s.status() == kOk);
    }
    for (unsigned i = 0; i < 12; ++i) assert(next(s, 8000 + 200 * i) != dpf::cabin_light);
    bool back = false;
    for (unsigned i = 0; i < 6; ++i) back = next(s, 40000 + 200 * i) == dpf::cabin_light || back;
    assert(back);
}

// while the engine unit is being unlocked the light is still read
void testUnlocking() {
    Table table = direct();
    Session s(table);
    Samples out;
    const std::vector<uint8_t> no(denied, denied + sizeof denied);
    const dpf::mask_t welcome = shown | dpf::monitor_metrics;
    unsigned lights = 0;
    for (unsigned i = 0; i < 60; ++i) {
        const long long time = 1000 + 300 * i;
        assert(s.queue(welcome, time) && s.begin(welcome, time));
        const bool engine = s.event().wake || s.metric() < dpf::metric_other;  // refused, its session too
        const std::vector<uint8_t> frame = engine ? no : reply(s.spec(), plausible(s.metric()));
        if (!engine && s.metric() == dpf::cabin_light) ++lights;
        s.receive(&frame[0], frame.size(), time + 30);
        s.sent(true, time + 45);
        s.take(out, time + 50);
    }
    assert(lights && s.status() == kOk);
}

// the log takes the light's first reading and each change after it, and no repeat
void testLog() {
    FILE* stream = tmpfile();
    assert(stream);
    Diagnostics diagnostics;
    Event event;
    event.metric = dpf::cabin_light;
    event.bytes = kLampBytes;
    const int values[] = {0, 0, 1, 1, 0};
    for (unsigned i = 0; i < 5; ++i) {
        event.value = values[i];
        diagnostics.log(stream, event, kOk);
    }
    rewind(stream);
    unsigned lines = 0;
    for (int c = fgetc(stream); c != EOF; c = fgetc(stream)) lines += c == '\n';
    fclose(stream);
    assert(lines == 3);
}

// every value is logged when it first comes and never again, however often it is read
void testLoggedOnce() {
    const Table table;
    Diagnostics diagnostics;
    Samples all;
    for (unsigned i = 0; i < dpf::metric_count; ++i) all.at[i].stamp_ms = 1000;
    FILE* stream = tmpfile();
    assert(stream);
    diagnostics.arrived(stream, table, all);
    const long once = ftell(stream);
    diagnostics.arrived(stream, table, all);
    assert(once > 0 && ftell(stream) == once && !fclose(stream));
}
}

int main() {
    testReply();
    testTurns();
    testSilent();
    testUnlocking();
    testLog();
    testLoggedOnce();
    puts("DPF reader cabin light checks passed");
}
