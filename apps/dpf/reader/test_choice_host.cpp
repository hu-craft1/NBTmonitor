// SPDX-License-Identifier: GPL-3.0-only
// a value with several identifiers: the first answer tells the car's family, the others follow it
#include "apps/dpf/reader/test_session_host.hpp"
#include <string>

namespace {
using namespace session_test;

const std::vector<uint8_t> bad(denied, denied + sizeof denied);

// the value as the control unit knows it under its second identifier
Spec second(const Table& table, unsigned metric) {
    Spec spec = table.at[metric];
    spec.did = spec.spare[0];
    return spec;
}

// a car that answers the first identifiers, like the N57 and the B47: nothing is ever asked twice
void testFirstFamily() {
    Table table = direct();
    Session s(table);
    Samples out;
    for (unsigned i = 0; i < dpf::metric_count; ++i) {
        if (!asked(i)) continue;
        assert(read(s, out, reply(table.at[i], plausible(i)), turn(i)) && s.event().choice == 1);
        assert(s.event().metric == i && s.event().id == table.at[i].did);
    }
}

// a car that answers the second identifiers, like the older N47: one refusal, then every value starts there
void testSecondFamily() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(s.spec().did == 0x44BE && read(s, out, bad, 1000) && s.status() == kOk);
    assert(s.metric() == dpf::soot && s.spec().did == 0x03EA && s.event().nrc == 0x31 && !out.at[dpf::soot].stamp_ms);
    assert(read(s, out, reply(second(table, dpf::soot), 1861), 2000) && s.event().choice == 2);
    assert(out.at[dpf::soot].value == 284);
    for (unsigned i = 1; i < dpf::metric_engine; ++i) {
        const Spec spec = table.at[i].spare[0] ? second(table, i) : table.at[i];  // the regeneration state has one
        assert(s.metric() == i && s.spec().did == spec.did);
        const long long time = 2000 + 1000 * i;
        assert(read(s, out, reply(spec, plausible(i)), time, dpf::dpf_metrics) && out.at[i].stamp_ms);
    }
    assert(s.status() == kOk && s.queue(dpf::dpf_metrics, 30000));
    assert(s.metric() == dpf::soot && s.spec().did == 0x03EA);
}

// a value the car does not have under any identifier is given up, and the values after it are not affected
void testMissing() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(read(s, out, bad, 1000) && read(s, out, reply(second(table, dpf::soot), 1861), 2000));
    assert(s.metric() == dpf::ash && s.spec().did == 0x03E9);
    assert(read(s, out, bad, 3000) && s.metric() == dpf::ash && s.spec().did == 0x44BD);
    assert(read(s, out, bad, 4000) && s.status() == kOk && !out.at[dpf::ash].stamp_ms);
    assert(s.queue(all, 5000) && s.metric() == dpf::since_km && !s.event().wake);
    assert(s.spec().did == 0x03EB && s.event().id == 0x03EB);
}

// a reply to the identifier that was refused cannot be taken for the answer to the next one
void testLate() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(read(s, out, bad, 1000) && s.queue(all, 2000) && s.begin(all, 2000));
    const std::vector<uint8_t> first = reply(table.at[dpf::soot], 1861);
    s.receive(&first[0], first.size(), 2030);
    assert(s.status() == kOk && !s.take(out, 2040));
    const std::vector<uint8_t> next = reply(second(table, dpf::soot), 1861);
    s.receive(&next[0], next.size(), 2050);
    s.sent(true, 2055);
    assert(s.take(out, 2060) && out.at[dpf::soot].value == 284 && s.event().choice == 2);
}

// a value that answered once and is then refused is given up, not asked under another identifier
void testSettled() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 1000));
    for (unsigned i = 1; i < dpf::metric_count; ++i)
        if (asked(i)) assert(read(s, out, reply(table.at[i], plausible(i)), 1000 + turn(i)));
    assert(s.metric() == dpf::soot && read(s, out, bad, 90000, unlit) && !out.at[dpf::soot].stamp_ms);
    assert(s.queue(unlit, 91000) && s.metric() == dpf::ash && s.spec().did == 0x44BD);
}
// the log names the value behind each of its identifiers, and nothing else
void testNames() {
    Table table = direct();
    assert(std::string(table.label(0x44BE)) == "soot" && std::string(table.label(0x03EA)) == "soot");
    assert(std::string(table.label(0x44BD)) == "ash" && std::string(table.label(0x03E9)) == "ash");
    assert(!*table.label(0xF150) && !*table.label(kExtended));
    Session v(table);
    assert(v.queue(all, 1000) && std::string(v.event().name) == "soot");
}
}

int main() {
    testNames();
    testFirstFamily();
    testSecondFamily();
    testMissing();
    testLate();
    testSettled();
    puts("DPF reader identifier choice checks passed");
}
