// SPDX-License-Identifier: GPL-3.0-only
// until a reading of the filter answers, its six are asked alone, however many values the page shows
#include "apps/dpf/reader/test_session_host.hpp"

namespace {
using namespace session_test;

const std::vector<uint8_t> bad(denied, denied + sizeof denied);
const dpf::mask_t engine = dpf::bit(dpf::rpm) | dpf::bit(dpf::coolant);
const dpf::mask_t welcome = dpf::monitor_metrics | dpf::tyre_metrics | dpf::bit(dpf::regen_status);

std::vector<uint8_t> session(unsigned did) {
    std::vector<uint8_t> uds;
    uds.push_back(0x50);
    uds.push_back(uint8_t(did));
    return wrap(did, uds);
}

// the twelve identifiers of the six are refused, one request after each pause, then the steps are asked
long long unlock(Session& s, Samples& out, long long time, long long pause, dpf::mask_t page) {
    for (unsigned i = 0; i < 12; ++i, time += pause) {
        assert(read(s, out, bad, time, page) && !s.event().wake);
        assert(dpf::monitor_metrics & dpf::bit(s.event().metric));
    }
    for (unsigned i = 0; i < kWakes; ++i, time += pause) {
        std::vector<uint8_t> frame = bad;
        if (kWake[i] >= unsigned(kSessionBase)) frame = session(kWake[i]);
        assert(read(s, out, frame, time, page) && s.event().wake && s.event().id == kWake[i]);
    }
    return time;
}

// replies so slow that a round takes longer than the pause after which refused values are asked again
void testSlow() {
    Table table = direct();
    Session s(table);
    Samples out;
    const long long pause = 1500, time = unlock(s, out, 1000, pause, welcome);
    assert(12 * pause > kAgainMs);
    assert(read(s, out, reply(table.at[dpf::soot], 1861), time, welcome) && s.event().metric == dpf::soot);
    assert(out.at[dpf::soot].value == 284 && s.status() == kOk);
}

// the engine's page opened first: the same run of requests, then its own values
void testOtherPage() {
    Table table = direct();
    Session s(table);
    Samples out;
    const long long time = unlock(s, out, 1000, 200, engine);
    assert(read(s, out, reply(table.at[dpf::soot], 1861), time, engine) && s.event().metric == dpf::soot);
    assert(read(s, out, reply(table.at[dpf::rpm], 9000), time + 200, engine) && s.event().metric == dpf::rpm);
}

// a car that never answers the filter's values: after three rounds the page's own values are asked
void testNever() {
    Table table = direct();
    Session s(table);
    Samples out;
    unsigned others = 0, sessions = 0;
    for (long long time = 1000; time < 120000; time += 200) {
        if (!s.queue(engine, time)) continue;
        assert(s.begin(engine, time));
        if (s.event().wake && s.spec().did == kExtended) ++sessions;
        if (!s.event().wake && s.event().metric == dpf::rpm) ++others;
        std::vector<uint8_t> frame = bad;
        if (s.event().wake && s.spec().did >= unsigned(kSessionBase)) frame = session(s.spec().did);
        s.receive(&frame[0], frame.size(), time + 30);
        s.sent(true, time + 45);
        s.take(out, time + 50);
    }
    assert(sessions == kRounds && others && s.status() == kOk);
}
}

int main() {
    testSlow();
    testOtherPage();
    testNever();
    puts("DPF reader unlock checks passed");
}
