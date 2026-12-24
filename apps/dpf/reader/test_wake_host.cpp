// SPDX-License-Identifier: GPL-3.0-only
// values are read at once; only when every one of them is refused is the extended session asked for
#include "apps/dpf/reader/test_session_host.hpp"

namespace {
using namespace session_test;

const std::vector<uint8_t> bad(denied, denied + sizeof denied);
const unsigned soot = dpf::bit(dpf::soot);

// the control unit's positive reply to a wake step: the timers of a session, or two bytes of data
std::vector<uint8_t> answer(unsigned did) {
    if (did >= unsigned(kSessionBase)) {
        const uint8_t session[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 6, 0x50, uint8_t(did), 0, 0x32, 1, 0xF4};
        return std::vector<uint8_t>(session, session + sizeof session);
    }
    Spec spec = Table().at[dpf::soot];
    spec.did = did;
    return reply(spec, 7);
}

// both identifiers of each of the filter's six are refused, from the given time on
void refuse(Session& s, Samples& out, long long time) {
    for (unsigned i = 0; i < 12; ++i) assert(read(s, out, bad, time + 200 * i, soot) && !s.event().wake);
}

void steps(Session& s, Samples& out, long long time) {
    for (unsigned i = 0; i < kWakes; ++i) {
        assert(read(s, out, answer(kWake[i]), time + 200 * i, soot));
        assert(s.event().wake && s.event().id == kWake[i] && !s.event().error && !out.at[dpf::soot].stamp_ms);
    }
}

// a car that answers in its default session is never asked for another one, and the first read is a value
void testAtOnce() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(s.queue(soot, 0) && !s.event().wake && s.event().id == 0x44BE);
    for (unsigned i = 1; i < 20; ++i) {
        Session next(table);
        assert(read(next, out, reply(table.at[dpf::soot], 1861), 1000 * i, soot) && !next.event().wake);
        assert(out.at[dpf::soot].value == 284);
    }
}

// refused: the steps follow at once, then the values are asked again from the first identifier
void testWake() {
    Table table = direct();
    Session s(table);
    Samples out;
    refuse(s, out, 1000);
    steps(s, out, 4000);
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 6000, soot) && !s.event().wake);
    assert(out.at[dpf::soot].value == 284 && s.status() == kOk);
    // the value answered and is refused later, as when the session is gone: the steps come again without a pause
    assert(read(s, out, bad, 7000, soot) && !s.event().wake);
    assert(s.queue(soot, 7200) && s.event().wake && s.spec().did == kExtended);
}

// refused again and again: three rounds with a pause between them, afterwards only the values are asked
void testRounds() {
    Table table = direct();
    Session s(table);
    Samples out;
    refuse(s, out, 1000);
    steps(s, out, 4000);
    long long time = 10000;
    for (unsigned round = 1; round < kRounds; ++round) {
        refuse(s, out, time);
        assert(!s.queue(soot, time + 3000) && !s.queue(soot, time + 3000 + kRetryMs - 1));
        steps(s, out, time + 3000 + kRetryMs);
        time += 20000;
    }
    refuse(s, out, time);
    assert(!s.queue(soot, time + 3000));
    assert(s.queue(soot, time + 3000 + kRetryMs) && !s.event().wake && s.spec().did == 0x44BE);
}

// one value refused while the others answer is asked again after a while, without any session
void testAgain() {
    Table table = direct();
    Session s(table);
    Samples out;
    const unsigned two = dpf::bit(dpf::soot) | dpf::bit(dpf::ash);
    assert(read(s, out, bad, 1000, two) && read(s, out, bad, 2000, two));
    for (long long time = 3000; time < 2000 + kAgainMs; time += 1000)
        assert(read(s, out, reply(table.at[dpf::ash], 46), time, two) && !s.event().wake && s.event().id == 0x44BD);
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 20000, two) && s.event().id == 0x44BE);
    assert(out.at[dpf::soot].value == 284 && !s.event().wake);
}

// the state of a regeneration may still answer when the values are refused: the session is asked for all the same
void testStatus() {
    Table table = direct();
    Session s(table);
    Samples out;
    const dpf::mask_t two = soot | dpf::bit(dpf::regen_status);
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 1000, two));
    assert(read(s, out, reply(table.at[dpf::regen_status], 3), 2000, two) && out.at[dpf::regen_status].value == 3);
    assert(read(s, out, bad, 3000, two) && s.queue(two, 4000) && s.event().wake && s.spec().did == kExtended);
}

// the session steps ask for service 10 with their mode, and only their own refusal and reply are theirs
void testFrames() {
    const std::vector<uint8_t> ask = request(kExtended), back = request(kDefault);
    assert(ask.size() == 11 && ask[8] == 2 && ask[9] == 0x10 && ask[10] == 3 && back[10] == 1);
    Spec step = Table().at[dpf::soot];
    step.did = kExtended;
    step.width = 0;
    Reading out;
    const std::vector<uint8_t> yes = answer(kExtended);
    assert(decode(step, &yes[0], yes.size(), out) == kValue && out.size == 4 && out.data[1] == 0x32);
    const uint8_t no[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x10, 0x22};
    assert(decode(step, no, sizeof no, out) == kDenied && out.nrc == 0x22);
    const std::vector<uint8_t> wrong = answer(kDefault);
    assert(late(kExtended, &wrong[0], wrong.size()) && !late(kExtended, &yes[0], yes.size()));
    assert(!late(kExtended, no, sizeof no) && late(0x44BE, &yes[0], yes.size()));
}

// the page leaves while a step is out: it is dropped and asked again; a step without an answer is passed over
void testLeave() {
    Table table = direct();
    Session s(table);
    Samples out;
    refuse(s, out, 1000);
    assert(s.queue(soot, 4000) && s.begin(soot, 4000) && s.spec().did == kExtended);
    s.restrictTo(0);
    const std::vector<uint8_t> first = answer(kExtended);
    s.receive(&first[0], first.size(), 4030);
    s.sent(true, 4035);
    assert(!s.take(out, 4050) && s.queue(soot, 5000) && s.event().wake && s.spec().did == kExtended);
    assert(s.begin(soot, 5000));
    s.sent(true, 5010);
    assert(s.check(5000 + kReplyMs) && s.take(out, 5000 + kReplyMs) && s.status() == kOk);
    assert(s.queue(soot, 8000) && s.spec().did == kWake[1]);
}
}

int main() {
    testAtOnce();
    testWake();
    testRounds();
    testAgain();
    testStatus();
    testFrames();
    testLeave();
    puts("DPF reader wake checks passed");
}
