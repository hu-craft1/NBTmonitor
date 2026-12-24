// SPDX-License-Identifier: GPL-3.0-only
// a pretend engine unit that answers with the bytes a B47 sent, and a session driven against it
#ifndef APPS_DPF_READER_TEST_LIST_HOST_HPP
#define APPS_DPF_READER_TEST_LIST_HOST_HPP
#include "apps/dpf/reader/test_session_host.hpp"

namespace list_test {
using namespace session_test;
using namespace dpf;

// what the pages ask for
const mask_t engine = bit(rpm) | bit(coolant) | bit(fuel_temp) | bit(oil_pressure) | bit(oil_target) |
                      bit(oil_level) | bit(oil_temp);
const mask_t turbo = bit(boost) | bit(boost_target) | bit(turbo_speed) | bit(air_mass) | bit(intake_temp) |
                     bit(charge_temp) | bit(ambient);
const mask_t injection = bit(rpm) | bit(inj_quantity) | bit(fuel_flow) | bit(rail) | bit(fuel_temp) |
                         bit(avg_consumption) | bit(rail_target) | bit(corr_1) | bit(corr_2) | bit(corr_3) |
                         bit(corr_4);
const mask_t battery = bit(voltage) | bit(voltage_dde) | bit(current) | bit(battery_temp) | bit(alternator) |
                       bit(outside_temp) | bit(battery_soc);
const mask_t filter = bit(soot) | bit(ash) | bit(since_km) | bit(filter_temp);

struct Value {
    unsigned did, raw, size;
};

// the first reading in the log of the car, standing with the engine idling
static const Value car[] = {
    {0x461B, 0x4D04, 2}, {0x4459, 0x2590, 2}, {0x427F, 0x2131, 2}, {0x42BC, 0x0522, 2}, {0x42BA, 0x0514, 2},
    {0x452B, 0x011D, 2}, {0x4517, 0x47E0, 2}, {0x4841, 0x1B08, 2}, {0x42C8, 0x2B8F, 2}, {0x4D67, 0x26BA, 2},
    {0x47DC, 0x01B3, 2}, {0x4846, 0x0C5F, 2}, {0x4843, 0x39D6, 2}, {0x4CF0, 0x8105, 2}, {0x45D4, 0x86BD, 2},
    {0x4748, 0x1ADE, 2}, {0x4715, 0x1B4E, 2}, {0x44D6, 0x0024, 2}, {0x5591, 0x7F78, 2}, {0x5592, 0x807E, 2},
    {0x5593, 0x7FEE, 2}, {0x5594, 0x8012, 2}, {0x428D, 0x7150, 2}, {0x4200, 0x83B6, 2}, {0x4286, 0x09BE, 2},
    {0x428C, 0x1C6A, 2}, {0x4290, 0x1B, 1}, {0x50A6, 0x0B05, 2}};

// the filter's values were not in that log
static const Value filtered[] = {{0x44BE, 1861, 2}, {0x44BD, 46, 2}, {0x44BF, 143000, 4}, {0x44EF, 9430, 2}};

struct Unit {
    bool lists, appends, second;  // has lists, adds to them, has a second list
    unsigned room;                // the values one list takes
    bool filter_listed, locked;   // adds the filter's values too; refuses them until its extended session
    unsigned empties, adds, reads, single_reads;
    std::vector<Value> defined[kLists];
    Unit() : lists(true), appends(true), second(true), room(kPerList), filter_listed(true), locked(false),
             empties(0), adds(0), reads(0), single_reads(0), defined() {}

    const Value* find(unsigned did, bool adding) const {
        for (unsigned i = 0; i < sizeof car / sizeof *car; ++i)
            if (car[i].did == did) return &car[i];
        for (unsigned i = 0; i < sizeof filtered / sizeof *filtered; ++i)
            if (filtered[i].did == did && !locked && (filter_listed || !adding)) return &filtered[i];
        return 0;
    }

    static std::vector<uint8_t> no(unsigned service, unsigned nrc) {
        std::vector<uint8_t> uds;
        add_to(uds, (0x7FU << 16) | (service << 8) | nrc, 3);
        return uds;
    }
    static void add_to(std::vector<uint8_t>& to, unsigned long raw, unsigned width) {
        session_test::add(to, raw, width);
    }

    // the unit's reply to one tunnel request
    std::vector<uint8_t> answer(const std::vector<uint8_t>& ask) {
        std::vector<uint8_t> uds;
        const unsigned service = ask[9];
        if (service == 0x10) {
            locked = false;
            add_to(uds, 0x5000U | ask[10], 2);
            return uds;
        }
        if (service == 0x2C) {
            if (!lists) return no(0x2C, 0x11);
            const unsigned list = ask[12] - 2;
            if (list >= unsigned(second ? kLists : 1)) return no(0x2C, 0x31);
            add_to(uds, (0x6CU << 24) | (unsigned(ask[10]) << 16) | (0xF300U + ask[12]), 4);
            if (ask[10] == 3) {
                ++empties;
                defined[list].clear();
                return uds;
            }
            const Value* value = find((unsigned(ask[13]) << 8) | ask[14], true);
            if (!value || value->size != ask[16] || defined[list].size() >= room) return no(0x2C, 0x31);
            if (!appends) defined[list].clear();
            ++adds;
            defined[list].push_back(*value);
            return uds;
        }
        const unsigned did = (unsigned(ask[10]) << 8) | ask[11];
        add_to(uds, 0x62, 1);
        add_to(uds, did, 2);
        if (did == 0xF302 || did == 0xF303) {
            const std::vector<Value>& list = defined[did - 0xF302];
            if (list.empty()) return no(0x22, 0x31);
            ++reads;
            for (unsigned i = 0; i < list.size(); ++i) add_to(uds, list[i].raw, list[i].size);
            return uds;
        }
        const Value* value = find(did, false);
        if (!value) return no(0x22, 0x31);
        ++single_reads;
        add_to(uds, value->raw, value->size);
        return uds;
    }
};

// the session of a page against the unit, a request every 100 ms, until so many more lists or rounds were read
struct Run {
    const Table& table;
    Unit& unit;
    Session session;
    Samples out;
    long long time;
    Run(const Table& t, Unit& u) : table(t), unit(u), session(t), out(), time(1000) {}

    void until(mask_t mask, unsigned rounds) {
        const unsigned goal = unit.reads + rounds, singles = unit.single_reads + 24 * rounds;
        for (unsigned i = 0; i < 2000 && unit.reads < goal && unit.single_reads < singles; ++i) {
            time += 200;
            out.retain(mask);
            if (!session.queue(mask, time) || !session.begin(mask, time)) continue;
            const std::vector<uint8_t> frame =
                wrap(session.spec().did, unit.answer(request(session.spec().did, session.spec().width)));
            session.receive(&frame[0], frame.size(), time + 30);
            session.sent(true, time + 45);
            session.take(out, time + 50);
        }
    }
};
}
#endif
