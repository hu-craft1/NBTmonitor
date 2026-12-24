// SPDX-License-Identifier: GPL-3.0-only
// the fault codes of the engine control unit as last read, and the page's one request to clear them
#ifndef APPS_DPF_FAULTS_HPP
#define APPS_DPF_FAULTS_HPP
#include "apps/dpf/record.hpp"

namespace dpf {
enum { max_faults = 40, faults_bytes = 640 };
enum { fault_failed_now = 0x01, fault_confirmed = 0x08 };  // bits of a code's status byte

struct Faults {
    uint64_t stamp_ms;          // zero when not read
    unsigned count;             // how many the unit reported
    uint32_t code[max_faults];  // the first ones: the code's three bytes, then its status byte

    Faults() : stamp_ms(0), count(0), code() {}
    unsigned listed() const { return count < unsigned(max_faults) ? count : unsigned(max_faults); }
};

// "F1 <ms> <count>" and one number per listed code
inline int format_faults(char* line, size_t size, const Faults& faults) {
    const unsigned long long ms = faults.stamp_ms;
    int used = snprintf(line, size, "F1 %llu %u", ms, faults.count);
    for (unsigned i = 0; i < faults.listed() && used > 0 && size_t(used) < size; ++i)
        used += snprintf(line + used, size - used, " %lu", (unsigned long)faults.code[i]);
    if (used <= 0 || size_t(used) + 2 > size) return -1;
    line[used++] = '\n';
    line[used] = 0;
    return used;
}

inline bool parse_faults(const char* line, Faults& out) {
    if (!line || strncmp(line, "F1", 2)) return false;
    const char* p = line + 2;
    long long ms, count, code;
    if (!detail::space(p) || !detail::number(p, ms, false) || !detail::space(p) ||
        !detail::number(p, count, false, 10000)) return false;
    Faults parsed;
    parsed.stamp_ms = (uint64_t)ms;
    parsed.count = unsigned(count);
    for (unsigned i = 0; i < parsed.listed(); ++i) {
        if (!detail::space(p) || !detail::number(p, code, false, 0xFFFFFFFFLL)) return false;
        parsed.code[i] = uint32_t(code);
    }
    if (*p++ != '\n' || *p) return false;
    out = parsed;
    return true;
}

// the page writes this line once, after the driver confirmed; the reader removes it before it clears
inline int format_clear(char* line, size_t size, uint64_t ms) {
    return snprintf(line, size, "C1 %llu\n", (unsigned long long)ms);
}

inline bool parse_clear(const char* line, uint64_t& ms) {
    long long stamp;
    if (!line || strncmp(line, "C1", 2)) return false;
    const char* p = line + 2;
    if (!detail::space(p) || !detail::number(p, stamp, false) || !stamp || *p++ != '\n' || *p) return false;
    ms = (uint64_t)stamp;
    return true;
}
}
#endif
