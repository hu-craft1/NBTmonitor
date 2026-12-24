// SPDX-License-Identifier: GPL-3.0-only
// the survey waits for the values to answer, takes every other read and never disturbs those of the page
#include "apps/dpf/reader/test_session_host.hpp"

namespace {
using namespace session_test;

const std::vector<uint8_t> bad(denied, denied + sizeof denied), hu(refused, refused + sizeof refused);
const unsigned soot = dpf::bit(dpf::soot);

// the positive reply to a survey read: two bytes of data, or a list without codes
std::vector<uint8_t> answer(unsigned did) {
    Spec spec = Table().at[dpf::soot];
    spec.did = did;
    return reply(spec, kind(did) == kFaultList ? 0 : 0x1234);
}

// nothing but the values is asked before one of them answers, and nothing at all when the survey was done
void testStart() {
    Table table = direct();
    Session s(table), done(table);
    s.survey(true);
    done.survey(false);
    Samples out;
    assert(read(s, out, bad, 1000, soot) && !s.event().survey);
    assert(read(s, out, bad, 2000, soot) && !s.event().survey);
    for (unsigned i = 0; i < 4; ++i) {
        assert(read(done, out, reply(table.at[dpf::soot], 1861), 1000 * i + 10, soot) && !done.event().survey);
    }
}

// one value, one survey read, and so on to the end; every kind of bad answer is passed over without counting
void testRun() {
    Table table = direct();
    Session s(table);
    s.survey(true);
    Samples out;
    long long time = 1000;
    for (unsigned i = 0; i < kSurveys; ++i, time += 10000) {
        assert(read(s, out, reply(table.at[dpf::soot], 1861), time, soot) && !s.event().survey);
        std::vector<uint8_t> frame = i % 3 == 0 ? answer(kSurvey[i]) : i % 3 == 1 ? bad : hu;
        if (i % 3 == 1) frame[6] = uint8_t(address(kSurvey[i]));  // the refusal comes from the unit that was asked
        assert(read(s, out, frame, time + 1000, soot) && s.status() == kOk);
        assert(s.event().survey && s.event().id == kSurvey[i] && s.event().last == (i + 1 == kSurveys));
        const bool list = kind(kSurvey[i]) == kFaultList;
        assert(i % 3 ? s.event().error != NULL : list ? s.event().size == 3 : s.event().data[1] == 0x34);
        assert(out.at[dpf::soot].value == 284 && out.at[dpf::soot].stamp_ms == uint64_t(time + 30));
    }
    for (unsigned i = 0; i < 3; ++i) {
        assert(read(s, out, reply(table.at[dpf::soot], 1861), time + 1000 * i, soot) && !s.event().survey);
    }
}

// the request for a regeneration may answer where the filter's values are refused: the session is asked for all
// the same, for its three rounds only, and the survey starts after the last one
void testGivenUp() {
    Table table = direct();
    Session s(table);
    s.survey(true);
    Samples out;
    const dpf::mask_t two = soot | dpf::bit(dpf::regen_wanted);
    unsigned sessions = 0, surveyed = 0;
    for (long long time = 1000; time < 600000; time += 200) {
        if (!s.queue(two, time)) continue;
        assert(s.begin(two, time));
        if (s.event().wake && s.spec().did == kExtended) ++sessions;
        if (s.event().survey) assert(sessions == kRounds && ++surveyed);
        const bool request = !s.event().wake && !s.event().survey && s.spec().did == 0x44BB;
        std::vector<uint8_t> frame = request ? reply(table.at[dpf::regen_wanted], 1) : bad;
        frame[6] = uint8_t(address(s.spec().did));
        s.receive(&frame[0], frame.size(), time + 30);
        s.sent(true, time + 45);
        s.take(out, time + 50);
    }
    assert(sessions == kRounds && surveyed == kSurveys && out.at[dpf::regen_wanted].stamp_ms && s.status() == kOk);
}

// a survey read without an answer is passed over; one the page left during is asked again
void testLeave() {
    Table table = direct();
    Session s(table);
    s.survey(true);
    Samples out;
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 1000, soot));
    assert(s.queue(soot, 2000) && s.begin(soot, 2000) && s.spec().did == kSurvey[0]);
    s.restrictTo(0);
    const std::vector<uint8_t> first = answer(kSurvey[0]);
    s.receive(&first[0], first.size(), 2030);
    s.sent(true, 2035);
    assert(!s.take(out, 2050));
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 3000, soot) && !s.event().survey);
    assert(s.queue(soot, 4000) && s.event().survey && s.spec().did == kSurvey[0] && s.begin(soot, 4000));
    s.sent(true, 4010);
    assert(s.check(4000 + kReplyMs) && s.take(out, 4000 + kReplyMs) && s.status() == kOk);
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 8000, soot) && !s.event().survey);
    assert(s.queue(soot, 9000) && s.spec().did == kSurvey[1]);
}
}

int main() {
    testStart();
    testRun();
    testGivenUp();
    testLeave();
    puts("DPF reader survey checks passed");
}
