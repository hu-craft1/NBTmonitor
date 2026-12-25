// SPDX-License-Identifier: GPL-3.0-only
// the values of the other pages: another width is not an error, and their refusal never asks for a session
#include "apps/dpf/reader/test_session_host.hpp"
#include <string>

namespace {
using namespace session_test;

const std::vector<uint8_t> bad(denied, denied + sizeof denied);
const dpf::mask_t engine = dpf::bit(dpf::rpm) | dpf::bit(dpf::coolant);

// the value in one byte more than the table says: left out, logged with the reply, and the session goes on
void testWidth() {
    Table table = direct();
    Session s(table);
    Samples out;
    Spec wide = table.at[dpf::rpm];
    wide.width = 4;
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 500, dpf::bit(dpf::soot)));
    for (unsigned i = 0; i < 2 * kMaxErrors; ++i) {
        assert(read(s, out, reply(wide, 9000), 1000 + 1000 * i, dpf::bit(dpf::rpm)));
        assert(std::string(s.event().error) == "width" && s.event().size == 16 && !out.at[dpf::rpm].stamp_ms);
    }
    assert(s.status() == kOk);
}

// after the filter answered, a page whose values are all refused waits and asks again, without a session
void testRefusedPage() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 1000, dpf::bit(dpf::soot)));
    assert(read(s, out, bad, 2000, engine) && read(s, out, bad, 3000, engine));
    assert(!s.queue(engine, 4000) && !s.queue(engine, 2000 + kAgainMs - 1));
    assert(s.queue(engine, 3000 + kAgainMs) && !s.event().wake && s.spec().did == 0x427F);
}

// nothing has answered yet: whatever the page, the filter's six are asked first, then the extended session
void testNothingYet() {
    Table table = direct();
    Session s(table);
    Samples out;
    for (unsigned i = 0; i < 12; ++i) {
        assert(read(s, out, bad, 1000 + 500 * i, engine) && !s.event().wake);
        assert(dpf::monitor_metrics & dpf::bit(s.event().metric));
    }
    assert(s.queue(engine, 8000) && s.event().wake && s.spec().did == kExtended);
}

// every value of the table is scaled into its plausible range, and the corrections keep their sign
void testScales() {
    Table table = direct();
    assert(table.readable() == (dpf::all_metrics & ~(kFollowers | kDerived)));
    Reading out;
    const std::vector<uint8_t> high = reply(table.at[dpf::corr_1], 0x807E);
    assert(decode(table.at[dpf::corr_1], &high[0], high.size(), out) == kValue && out.value == 38);
    const std::vector<uint8_t> low = reply(table.at[dpf::corr_2], 0x7F78);
    assert(decode(table.at[dpf::corr_2], &low[0], low.size(), out) == kValue && out.value == -42);
    const std::vector<uint8_t> speed = reply(table.at[dpf::rpm], 20206);
    assert(decode(table.at[dpf::rpm], &speed[0], speed.size(), out) == kValue && out.value == 1850);
    const std::vector<uint8_t> volts = reply(table.at[dpf::voltage], 33600);
    assert(decode(table.at[dpf::voltage], &volts[0], volts.size(), out) == kValue && out.value == 144);
}

// six cylinders inject half as much again as four, and the reader knows which from what the page asks
void testFlow() {
    const dpf::mask_t quantity = dpf::bit(dpf::inj_quantity), fifth = dpf::bit(dpf::corr_5);
    assert(cylinders(quantity | fifth, 4) == 6 && cylinders(quantity, 6) == 4 && cylinders(fifth, 6) == 6);
    Table table = direct();
    assert(table.at[dpf::corr_5].did == 0x5595 && table.at[dpf::corr_6].did == 0x5596);
    Samples out;
    out.at[dpf::rpm].stamp_ms = out.at[dpf::inj_quantity].stamp_ms = 1000;
    out.at[dpf::rpm].value = 800;
    out.at[dpf::inj_quantity].value = 80;
    derive(table, out, 4);
    assert(out.at[dpf::fuel_flow].value == 9);
    derive(table, out, 6);
    assert(out.at[dpf::fuel_flow].value == 14);
}
}

int main() {
    testFlow();
    testWidth();
    testRefusedPage();
    testNothingYet();
    testScales();
    puts("DPF reader page value checks passed");
}
