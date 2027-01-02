// SPDX-License-Identifier: GPL-3.0-only
// an engine unit that answers through its lists only and refuses some requests for a moment: every value comes back
#include "apps/dpf/reader/test_list_host.hpp"

namespace {
using namespace list_test;

// the unit's reply to one request, a value asked by itself being refused
std::vector<uint8_t> listed_only(Unit& unit, const std::vector<uint8_t>& ask) {
    const unsigned did = (unsigned(ask[10]) << 8) | ask[11];
    return ask[9] == 0x22 && did != 0xF302 && did != 0xF303 ? Unit::no(0x22, 0x31) : unit.answer(ask);
}

bool fresh(const Samples& out, mask_t page, long long now_ms) {
    for (unsigned i = 0; i < metric_count; ++i)
        if ((page & bit(i)) && out.at[i].stamp_ms + 2000 < uint64_t(now_ms)) return false;
    return true;
}

// after the first requests some are refused for the reason given; whether the page is whole 20 s later, its lists
// filled once and only read from then on. worn: a page with a value the unit never gives was shown a minute before
bool back(mask_t page, unsigned first, unsigned count, unsigned nrc, bool worn = false) {
    Table table;
    Unit unit;
    Session s(table);
    Samples out;
    const long long begin_ms = 61000;
    long long end_ms = begin_ms + 600000;  // ten minutes for the refusals to be sent
    unsigned asked = 0;
    long long filled_ms = 0;
    for (long long time = worn ? 1000 : begin_ms; time < end_ms; time += 20) {
        const mask_t shown = time < begin_ms ? battery : page;
        if (!s.queue(shown, time) || !s.begin(shown, time)) continue;
        const unsigned did = s.spec().did;
        const std::vector<uint8_t> ask = request(did, s.spec().width);
        if (ask[9] == 0x2C) filled_ms = time;
        const bool refuse = time >= begin_ms && asked >= first && asked < first + count;
        if (time >= begin_ms && ++asked == first + count) end_ms = time + 20000;
        const std::vector<uint8_t> frame = wrap(did, refuse ? Unit::no(ask[9], nrc) : listed_only(unit, ask));
        s.receive(&frame[0], frame.size(), time + 5);
        s.sent(true, time + 8);
        s.take(out, time + 10);
        time += 30;
    }
    return asked >= first + count && s.status() == kOk && fresh(out, page, end_ms) && filled_ms < end_ms - 5000;
}

// 22 is a unit that cannot answer now, 21 a busy one; an engine that starts may refuse a few requests or a hundred
void testPassing(mask_t page) {
    for (unsigned first = 0; first < 24; ++first) {
        assert(back(page, first, 1, 0x22) && back(page, first, 3, 0x21));
        assert(back(page, first, 12, 0x22) && back(page, first, 120, 0x22));
    }
}

// one that says it does not have any of them: the lists are given up and tried again. said once, of a value it
// does have, it leaves out no value and no list either
void testGivenUp(mask_t page) {
    for (unsigned first = 0; first < 24; ++first) {
        assert(back(page, first, 120, 0x31));
        assert(back(page, first, 1, 0x31) && back(page, first, 2, 0x31));
        assert(back(page, first, 1, 0x31, true) && back(page, first, 2, 0x31, true));
    }
}

// a value the unit never gives is tried again a few times, then the lists are left as they are
void testNeverGiven() {
    Table table;
    Unit unit;
    Session s(table);
    Samples out;
    unsigned empties = 0;
    for (long long time = 1000; time < 300000; time += 50) {
        if (time == 120000) empties = unit.empties;
        if (!s.queue(battery, time) || !s.begin(battery, time)) continue;
        const unsigned did = s.spec().did;
        const std::vector<uint8_t> frame = wrap(did, listed_only(unit, request(did, s.spec().width)));
        s.receive(&frame[0], frame.size(), time + 5);
        s.sent(true, time + 8);
        s.take(out, time + 10);
    }
    assert(fresh(out, battery & ~bit(battery_soc), 300000) && !out.at[battery_soc].stamp_ms);
    assert(empties && unit.empties == empties);
}
}

int main() {
    testPassing(engine);
    testPassing(turbo);
    testPassing(battery & ~bit(battery_soc));
    testGivenUp(engine);
    testGivenUp(turbo);
    testGivenUp(filter);
    testNeverGiven();
    puts("DPF reader passing refusal checks passed");
}
