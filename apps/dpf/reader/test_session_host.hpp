// SPDX-License-Identifier: GPL-3.0-only
// what the read session tests share: the control unit's replies, a plausible raw value and one complete read
#ifndef APPS_DPF_READER_TEST_SESSION_HOST_HPP
#define APPS_DPF_READER_TEST_SESSION_HOST_HPP
#include "apps/dpf/reader/session.hpp"
#include <assert.h>

namespace session_test {
using namespace dpf_reader;
const dpf::mask_t all = dpf::all_metrics, unlit = all & ~(dpf::mask_t(1) << dpf::cabin_light);

// the time of a value's read in a whole round: a second apart, the fault codes' before the cabin light is old
inline long long turn(unsigned i) { return 1000 * (i + 1) - (i == dpf::fault_count ? 600 : 0); }

// the tunnel's answer around one reply of the unit that the request went to
inline std::vector<uint8_t> wrap(unsigned did, const std::vector<uint8_t>& uds) {
    const uint8_t head[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, uint8_t(address(did)), 0, uint8_t(uds.size())};
    std::vector<uint8_t> frame(head, head + sizeof head);
    frame.insert(frame.end(), uds.begin(), uds.end());
    return frame;
}

inline void add(std::vector<uint8_t>& to, unsigned long raw, unsigned width) {
    for (unsigned i = width; i > 0; --i) to.push_back(uint8_t(raw >> (8 * (i - 1))));
}

// a value of the spec's width; a wheel block with raw millibar; or raw fault codes from 0x245700 on
inline std::vector<uint8_t> reply(const Spec& spec, unsigned long raw) {
    std::vector<uint8_t> uds;
    if (kind(spec.did) == kFaultList) {
        add(uds, 0x59020C, 3);
        for (unsigned long i = 0; i < raw; ++i) add(uds, ((0x245700 + 0x100 * i) << 8) | 0x2F, 4);
        return wrap(spec.did, uds);
    }
    uds.push_back(0x62);
    add(uds, spec.did & 0xFFFF, 2);
    if (spec.width == kLampBytes) {  // on or off, then how bright
        add(uds, raw, 1);
        add(uds, raw ? 100 : 0, 1);
        return wrap(spec.did, uds);
    }
    if (spec.width == kClutchBytes) {  // clutches A to E, each one more than the one before
        for (unsigned i = 0; i < 5; ++i) add(uds, raw + i, 2);
        return wrap(spec.did, uds);
    }
    if (spec.width != kTyreBytes) {
        add(uds, raw, spec.width);
        return wrap(spec.did, uds);
    }
    add(uds, 0x1A2B3C4D, 4);
    add(uds, (spec.did & 0xFFFF) - 0xDCD5, 1);
    add(uds, raw, 2);
    add(uds, 21, 1);
    add(uds, 2400, 2);
    return wrap(spec.did, uds);
}

const uint8_t denied[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x22, 0x31};
const uint8_t refused[] = {0xF0, 0x63, 0x7F, 0x31, 0x22}, pending[] = {0xF0, 0x63, 0x7F, 0x31, 0x78};

// a raw value inside the plausible range of every default metric
inline unsigned long plausible(unsigned metric) {
    if (metric == dpf::cabin_light) return 1;
    if (metric >= dpf::metric_other) return metric == dpf::fault_count ? 2 : 2300;
    if (metric >= dpf::metric_engine) {
        const Spec spec = Table().at[metric];
        return (unsigned long)(((spec.low + spec.high) / 2.0 - spec.add) / spec.mul);
    }
    if (metric == dpf::regen_wanted || metric == dpf::regen_locked || metric == dpf::regen_status) return 1;
    return metric == dpf::pressure_diff ? 22000 : 3000;
}

// whether a metric is asked for by itself
inline bool asked(unsigned metric) { return !((kFollowers | kDerived) & dpf::bit(metric)); }

// a table that asks every value by itself, without the engine unit's list
inline Table direct() {
    Table table;
    table.list = false;
    return table;
}

// one complete read at the given time
inline bool read(Session& s, Samples& out, const std::vector<uint8_t>& frame, long long time, dpf::mask_t mask = all) {
    if (!s.queue(mask, time) || !s.begin(mask, time)) return false;
    s.receive(&frame[0], frame.size(), time + 30);
    assert(!s.take(out, time + 40));
    s.sent(true, time + 45);
    return s.take(out, time + 50);
}
}
#endif
