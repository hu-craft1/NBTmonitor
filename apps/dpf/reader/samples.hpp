// SPDX-License-Identifier: GPL-3.0-only
// exit codes, timing and the samples the reader publishes
#ifndef APPS_DPF_READER_SAMPLES_HPP
#define APPS_DPF_READER_SAMPLES_HPP
#include "apps/dpf/reader/wire.hpp"

namespace dpf_reader {
enum Status { kOk = 0, kUsage = 2, kLink = 3, kRegistry = 4, kExchange = 5, kLocal = 6, kLocked = 7 };
enum { kGapMs = 100, kListGapMs = 30, kReplyMs = 2000, kPendingMs = 5000, kFreshMs = 1000, kLockWaitMs = 12000 };
// the reader stays this long after the page is left, so the values are there at once when it comes back
enum { kIdleMs = 300000 };
// after an unusable answer the next read waits longer; this many in a row end the session
enum { kBackoffMs = 1000, kMaxErrors = 5, kRetryMs = 5000, kSeen = 3 };
enum { kAgainMs = 10000 };  // a refused value is asked again this long after the first refusal
// the fault codes are read this often; the tyre pressure unit rests after this many reads without an answer
enum { kFaultsMs = 3000, kTyreTries = 2, kTyrePauseMs = 30000, kClearFreshMs = 5000 };
enum { kLampMs = 900, kLampChanges = 20 };

struct Event {
    unsigned metric, id, raw, bytes, nrc, choice;  // choice: which identifier of the value answered, from 1
    int value;
    unsigned size;  // the length of a wake step's data or of an unusable frame, and its first bytes
    uint8_t data[kDataBytes];
    bool wake, survey, last;  // last: the survey ends with this read
    bool clear;               // the clearing of the fault codes
    bool list;                // a request of the engine unit's list
    const char* name;  // the value of the identifier, when it is one of the DPF values
    long long elapsed_ms;
    const char* error;  // set on a failure and on a skipped reading
    Event()
        : metric(0), id(0), raw(0), bytes(0), nrc(0), choice(0), value(0), size(0), data(), wake(false), survey(false),
          last(false), clear(false), list(false), name(""), elapsed_ms(0), error(NULL) {}
};

struct Samples {
    dpf::Sample at[dpf::metric_count];
    dpf::Faults faults;

    Samples() : at(), faults() {}

    bool retain(dpf::mask_t mask) {
        bool changed = false;
        for (unsigned i = 0; i < dpf::metric_count; ++i) {
            if ((mask & dpf::bit(i)) || !at[i].stamp_ms) continue;
            at[i] = dpf::Sample();
            changed = true;
        }
        if (!(mask & dpf::bit(dpf::fault_count))) faults = dpf::Faults();
        return changed;
    }

    bool any() const {
        for (unsigned i = 0; i < dpf::metric_count; ++i)
            if (at[i].stamp_ms) return true;
        return false;
    }

    int format(char* data, size_t capacity) const { return dpf::format_record(data, capacity, at); }
};
}
#endif
