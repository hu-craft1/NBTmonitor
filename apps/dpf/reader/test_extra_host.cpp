// SPDX-License-Identifier: GPL-3.0-only
// the tyre pressures of another control unit, the fault codes and their confirmed clearing
#include "apps/dpf/reader/test_session_host.hpp"
#include <string>

namespace {
using namespace session_test;

const dpf::mask_t codes = dpf::bit(dpf::fault_count);

void testTyres() {
    Table table = direct();
    Session s(table);
    Samples out;
    const std::vector<uint8_t> ask = request(table.at[dpf::tyre_fl].did);
    assert(ask.size() == 12 && ask[6] == 0x20 && ask[9] == 0x22 && be16(&ask[10]) == 0xDCD5);
    // the second block says it is the rear left wheel
    Spec block = table.at[dpf::tyre_fr];
    std::vector<uint8_t> frame = reply(block, 3260);  // absolute: 2.3 bar over the air around
    frame[16] = 2;
    assert(read(s, out, frame, 1000, dpf::bit(dpf::tyre_fr)) && out.at[dpf::tyre_rl].value == 23);
    assert(!out.at[dpf::tyre_fr].stamp_ms && s.event().size == frame.size() && s.event().bytes == kTyreBytes);
    assert(read(s, out, reply(block, 0xFFFF), 2000, dpf::bit(dpf::tyre_fr)));
    assert(std::string(s.event().error) == "out-of-range" && out.at[dpf::tyre_rl].value == 23 && s.event().size);
    // a tyre holding no more than the air around is flat, a reading under half of that is none
    assert(read(s, out, reply(block, 990), 2400, dpf::bit(dpf::tyre_fr)) && out.at[dpf::tyre_fr].value == 0);
    assert(out.at[dpf::tyre_fr].stamp_ms);
    assert(read(s, out, reply(block, 0), 2700, dpf::bit(dpf::tyre_fr)));
    assert(std::string(s.event().error) == "out-of-range");
    // a reply of the engine unit is never taken for one of the tyre unit
    assert(s.queue(dpf::tyre_metrics, 3000) && s.begin(dpf::tyre_metrics, 3000));
    const std::vector<uint8_t> foreign = reply(table.at[dpf::soot], 1861);
    s.receive(&foreign[0], foreign.size(), 3010);
    s.sent(true, 3020);
    assert(!s.take(out, 3030));
}

// a car without that unit: after two reads without an answer the engine's values go on alone for a while
void testSilentTyres() {
    Table table = direct();
    Session s(table);
    Samples out;
    const dpf::mask_t both = dpf::bit(dpf::soot) | dpf::tyre_metrics;
    long long time = 1000;
    for (unsigned silent = 0; silent < kTyreTries; time += 3000) {
        assert(s.queue(both, time) && s.begin(both, time));
        const bool tyre = address(s.spec().did) == kTyreEcu;
        const std::vector<uint8_t> frame = reply(table.at[dpf::soot], 1861);
        if (!tyre) s.receive(&frame[0], frame.size(), time + 30);
        s.sent(true, time + 45);
        assert(s.check(time + kReplyMs) && s.take(out, time + kReplyMs) && s.status() == kOk);
        silent += tyre;
    }
    for (unsigned i = 0; i < 8; ++i, time += 1000) {
        assert(read(s, out, reply(table.at[dpf::soot], 1861), time, both) && s.event().id == 0x44BE);
    }
    assert(!s.queue(dpf::tyre_metrics, time) && s.queue(dpf::tyre_metrics, time + kTyrePauseMs));
}

void testFaults() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(read(s, out, reply(table.at[dpf::fault_count], 2), 1000, codes) && s.event().id == kReadFaults);
    assert(out.at[dpf::fault_count].value == 2 && out.faults.count == 2 && out.faults.stamp_ms == 1030);
    assert(out.faults.code[0] == 0x2457002F && out.faults.code[1] == 0x2458002F);
    assert(!s.queue(codes, 2000));
    // the pause is the codes' own: another page's values are asked at once
    assert(s.queue(dpf::bit(dpf::soot), 2000));
    Session again(table);
    assert(read(again, out, reply(table.at[dpf::fault_count], 2), 1000, codes));
    assert(!again.queue(codes, 2000) && again.queue(codes, 1050 + kFaultsMs + 1));
    char line[dpf::faults_bytes];
    dpf::Faults back;
    assert(dpf::format_faults(line, sizeof line, out.faults) > 0 && !strncmp(line, "F1 1030 2 ", 10));
    assert(dpf::parse_faults(line, back) && back.count == 2 && back.code[1] == 0x2458002F);
    assert(!dpf::parse_faults("F1 1 2 5\n", back) && back.count == 2);
}

// the clearing goes out once as the next request, and the list is read again right after it
void testClear() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(read(s, out, reply(table.at[dpf::fault_count], 1), 1000, codes));
    s.askClear();
    assert(s.queue(codes, 1200) && s.event().clear && s.spec().did == kClearFaults);
    const std::vector<uint8_t> ask = request(s.spec().did);
    assert(ask.size() == 13 && ask[6] == 0x12 && ask[8] == 4 && ask[9] == 0x14 && ask[12] == 0xFF);
    assert(s.begin(codes, 1200));
    const std::vector<uint8_t> done = wrap(kClearFaults, std::vector<uint8_t>(1, 0x54));
    s.restrictTo(0);  // leaving the page does not stop it
    s.receive(&done[0], done.size(), 1230);
    s.sent(true, 1240);
    assert(s.take(out, 1250) && !s.event().error && !out.faults.stamp_ms && !out.at[dpf::fault_count].stamp_ms);
    assert(read(s, out, reply(table.at[dpf::fault_count], 0), 2000, codes) && !s.event().clear);
    assert(out.faults.stamp_ms && !out.faults.count && out.at[dpf::fault_count].stamp_ms);
    // a unit that refuses says so in the log, and the codes stay
    s.askClear();
    const uint8_t no[] = {0x7F, 0x14, 0x22};
    assert(read(s, out, wrap(kClearFaults, std::vector<uint8_t>(no, no + 3)), 3000, codes));
    assert(std::string(s.event().error) == "denied" && s.event().nrc == 0x22 && s.status() == kOk);
}
}

int main() {
    testTyres();
    testSilentTyres();
    testFaults();
    testClear();
    puts("DPF reader tyre and fault checks passed");
}
