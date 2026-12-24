// SPDX-License-Identifier: GPL-3.0-only
// the diagnostic tunnel request to a control unit and the decoding of its reply
#ifndef APPS_DPF_READER_WIRE_HPP
#define APPS_DPF_READER_WIRE_HPP
#include "apps/dpf/reader/reading.hpp"
#include <vector>

namespace dpf_reader {
// one identifier, a session mode, the pending and confirmed fault codes, the clearing of all codes, or the
// emptying and filling of the list. size is the width of the value that is added to it
inline std::vector<uint8_t> request(unsigned did, unsigned size = 0) {
    const uint8_t head[] = {0x63, 0xF0, 0x31, 0x01, 0x0F, 0x0B, uint8_t(address(did)), 0};
    std::vector<uint8_t> frame(head, head + sizeof head);
    const uint8_t read[] = {3, 0x22, uint8_t(did >> 8), uint8_t(did)}, session[] = {2, 0x10, uint8_t(did)};
    const uint8_t list[] = {3, 0x19, 0x02, 0x0C}, clear[] = {4, 0x14, 0xFF, 0xFF, 0xFF};
    const uint8_t empty[] = {4, 0x2C, 0x03, 0xF3, uint8_t(did)};
    const uint8_t add[] = {8, 0x2C, 0x01, 0xF3, uint8_t(0x02 + kind(did) - kAdd), uint8_t(did >> 8), uint8_t(did), 1,
                           uint8_t(size)};
    if (kind(did) == kEmpty) frame.insert(frame.end(), empty, empty + sizeof empty);
    else if (kind(did) >= kAdd) frame.insert(frame.end(), add, add + sizeof add);
    else if (kind(did) == kSession) frame.insert(frame.end(), session, session + sizeof session);
    else if (kind(did) == kFaultList) frame.insert(frame.end(), list, list + sizeof list);
    else if (kind(did) == kClear) frame.insert(frame.end(), clear, clear + sizeof clear);
    else frame.insert(frame.end(), read, read + sizeof read);
    return frame;
}

// a well formed positive reply to something else: the answer to an earlier request that came late
inline bool late(unsigned did, const uint8_t* p, size_t size) {
    static const uint8_t head[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B};
    if (!p || size < 10 || memcmp(p, head, sizeof head)) return false;
    if (p[6] != address(did)) return true;
    if (p[9] == 0x62) return kind(did) != kRead || (size >= 12 && be16(p + 10) != (did & 0xFFFF));
    if (p[9] == 0x50) return kind(did) != kSession || (size >= 11 && p[10] != uint8_t(did));
    if (p[9] == 0x59) return kind(did) != kFaultList;
    if (p[9] == 0x6C) return kind(did) < kEmpty || (size >= 11 && p[10] != (kind(did) == kEmpty ? 3 : 1));
    return p[9] == 0x54 && kind(did) != kClear;
}

// the tunnel answer is F0 63 71 01 0F 0B, the unit's address, a length, then the unit's own reply
inline Result decode(const Spec& spec, const uint8_t* p, size_t size, Reading& out) {
    static const uint8_t service[] = {0x22, 0x10, 0x19, 0x14, 0x2C, 0x2C, 0x2C};
    out = Reading();
    if (!spec.did || !p || size < 5 || be16(p) != 0xF063) return kBad;
    if (size == 5 && p[2] == 0x7F && p[3] == 0x31) {
        out.nrc = p[4];
        return p[4] == 0x78 ? kPending : kRefused;
    }
    if (size < 10 || p[2] != 0x71 || p[3] != 1 || be16(p + 4) != 0x0F0B || p[6] != address(spec.did)) return kBad;
    const unsigned count = be16(p + 7);
    if (size - 9 != count) return kBad;
    const uint8_t* uds = p + 9;
    const unsigned what = kind(spec.did);
    if (count == 3 && uds[0] == 0x7F && uds[1] == service[what]) {
        out.nrc = uds[2];
        return uds[2] == 0x78 ? kPending : kDenied;
    }
    if (what == kFaultList) return fault_list(uds, count, out);
    if (what == kClear) return uds[0] == 0x54 ? kValue : kBad;
    if (what >= kEmpty) return count >= 2 && uds[0] == 0x6C ? kValue : kBad;
    if (!spec.width) return any(uds, count, spec.did, out);
    if (count < 3 || uds[0] != 0x62 || be16(uds + 1) != (spec.did & 0xFFFF)) return kBad;
    if (spec.width == kTyreBytes) return tyre(uds + 3, count - 3, spec, out);
    if (spec.width == kLampBytes) return lamp(uds + 3, count - 3, out);
    if (spec.width == kClutchBytes) return clutches(uds + 3, count - 3, out);
    if (spec.width == kListBytes) return any(uds, count, spec.did, out);
    if (count != 3 + spec.width) return kShape;  // the unit has the value, in another width than the table says
    out.value = convert(spec, uds + 3);
    for (unsigned i = 0; i < spec.width; ++i) out.raw = (out.raw << 8) | uds[3 + i];
    return out.value > spec.high ? kRange : kValue;
}
}
#endif
