// SPDX-License-Identifier: GPL-3.0-only
// what one reply holds: a scaled value, a wheel's pressure or the list of fault codes
#ifndef APPS_DPF_READER_READING_HPP
#define APPS_DPF_READER_READING_HPP
#include "apps/dpf/faults.hpp"
#include "apps/dpf/reader/wake.hpp"
#include "apps/dpf/reader/table.hpp"

namespace dpf_reader {
enum Result { kBad, kPending, kRefused, kDenied, kShape, kRange, kValue };

struct Reading {
    int value;
    unsigned raw, nrc, size;  // size and data are the whole reply and its first bytes, for a width of zero
    unsigned slot;            // the metric a tyre's block belongs to, metric_count for every other reply
    uint8_t data[kDataBytes];
    int clutch[5];  // clutches A to E of one gearbox reply
    dpf::Faults faults;
    Reading() : value(0), raw(0), nrc(0), size(0), slot(dpf::metric_count), data(), clutch(), faults() {}
};

inline unsigned be16(const uint8_t* p) { return (unsigned(p[0]) << 8) | p[1]; }

inline int convert(const Spec& spec, const uint8_t* data) {
    unsigned long raw = 0;
    for (unsigned i = 0; i < spec.width; ++i) raw = (raw << 8) | data[i];
    const bool negative = spec.is_signed && (data[0] & 0x80);
    const double signed_raw = negative ? double(raw) - double(1ULL << (8 * spec.width)) : double(raw);
    const double value = signed_raw * spec.mul + spec.add;
    if (value < spec.low || value > spec.high) return spec.high + 1;
    return int(value < 0 ? value - 0.5 : value + 0.5);
}

// a positive reply of any length, as asked for by a wake step: an identifier and its data, or a mode and its timers
inline Result any(const uint8_t* uds, unsigned count, unsigned did, Reading& out) {
    const bool session = kind(did) == kSession;
    const unsigned head = session ? 2 : 3;
    if (count < head || uds[0] != (session ? 0x50 : 0x62) ||
        (session ? uds[1] != uint8_t(did) : be16(uds + 1) != (did & 0xFFFF))) return kBad;
    out.size = count - head;
    memcpy(out.data, uds + head, out.size < kDataBytes ? out.size : size_t(kDataBytes));
    return kValue;
}

// one wheel's block: a 4 byte sensor number, the wheel (0 front left, 1 front right, 2 rear left, 3 rear right),
// the unit sends absolute millibar: under the first nothing was measured, the air around is the second
enum { kNoPressure = 500, kAirPressure = 1000 };

// the pressure, the temperature and the set pressure; the value is in tenths of a bar over the air around
inline Result tyre(const uint8_t* data, unsigned size, const Spec& spec, Reading& out) {
    if (size < kTyreBytes) return kShape;
    const unsigned wheel = data[4];
    out.raw = be16(data + 5);
    out.value = out.raw > kAirPressure ? int((out.raw - kAirPressure + 50) / 100) : 0;
    if (wheel > 3 || out.raw < kNoPressure || out.value > spec.high) return kRange;
    out.slot = dpf::tyre_fl + wheel;
    return kValue;
}

// a lamp's status: two figures of one size, on or off and then the brightness
inline Result lamp(const uint8_t* data, unsigned size, Reading& out) {
    if (!size || size > 4) return kShape;
    for (unsigned i = 0; i < (size + 1) / 2; ++i) out.raw = (out.raw << 8) | data[i];
    out.value = out.raw != 0;
    return kValue;
}

// five clutches, A to E, each a signed 16 bit figure with the high byte first
inline Result clutches(const uint8_t* data, unsigned size, Reading& out) {
    if (size != 10) return kShape;
    for (unsigned i = 0; i < 5; ++i) out.clutch[i] = int16_t(be16(data + 2*i));
    out.raw = be16(data);
    out.value = out.clutch[0];
    return kValue;
}

// 59 02, the status bits the unit knows, then three bytes of code and one of status for each fault
inline Result fault_list(const uint8_t* uds, unsigned count, Reading& out) {
    if (count < 3 || uds[0] != 0x59 || uds[1] != 0x02 || (count - 3) % 4) return kBad;
    out.faults.count = (count - 3) / 4;
    for (unsigned i = 0; i < out.faults.listed(); ++i) {
        const uint8_t* at = uds + 3 + 4*i;
        out.faults.code[i] = (uint32_t(be16(at)) << 16) | be16(at + 2);
    }
    out.value = int(out.faults.count);
    out.size = count;
    memcpy(out.data, uds, count < kDataBytes ? count : size_t(kDataBytes));
    return kValue;
}
}
#endif
