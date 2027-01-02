// SPDX-License-Identifier: GPL-3.0-only
// the reader's log: bounded, each value and each refusal once, so it stays short however long the reader runs
#ifndef APPS_DPF_READER_DIAGNOSTICS_HPP
#define APPS_DPF_READER_DIAGNOSTICS_HPP
#include "apps/dpf/reader/samples.hpp"

namespace dpf_reader {
enum { kListLines = 12, kRefusals = 24 };

class Diagnostics {
public:
    Diagnostics() : first_(0), got_(0), skipped_(), refusals_(), light_(0), changes_(0), lists_(0) {}

    // each value once, when it first arrives by whichever way, so the log shows what this car gives
    void arrived(FILE* stream, const Table& table, const Samples& samples) {
        for (unsigned i = 0; i < dpf::fuel_flow; ++i) {  // the flow is computed: what it comes from is logged
            // the last two rapid fill times have no bit to be remembered by
            if (!samples.at[i].stamp_ms || !dpf::bit(i) || (got_ & dpf::bit(i))) continue;
            got_ |= dpf::bit(i);
            fprintf(stream, "nbt_dpf got %s=%d\n", table.at[i].name, samples.at[i].value);
        }
    }

    // each metric reports its first reading, and each identifier that is skipped for it, once per process
    void log(FILE* stream, const Event& event, Status status) {
        const dpf::mask_t flag = dpf::bit(event.metric);
        // the cabin light is logged again at each of its first changes, to check it against the real one
        if (event.metric == dpf::cabin_light && event.bytes && !event.error && event.value != light_ &&
            changes_ < kLampChanges) {
            light_ = event.value;
            ++changes_;
            first_ &= ~flag;
        }
        if (status != kOk) {
            fprintf(stream, "nbt_dpf status=%d did=%04X error=%s nrc=%02X", int(status), event.id,
                    event.error ? event.error : "unknown", event.nrc);
            tail(stream, event);
        } else if (event.clear) {
            fprintf(stream, "nbt_dpf clear faults %s nrc=%02X", event.error ? event.error : "answered", event.nrc);
            tail(stream, event);
            first_ &= ~dpf::bit(dpf::fault_count);  // the list that follows is logged again
        } else if (event.list) {
            listed(stream, event);
        } else if (event.wake) {
            fprintf(stream, "nbt_dpf session step did=%04X %s nrc=%02X", event.id,
                    event.error ? event.error : "answered", event.nrc);
            tail(stream, event);
        } else if (event.survey) {
            fprintf(stream, "nbt_dpf survey did=%04X %s nrc=%02X", event.id, event.error ? event.error : "answered",
                    event.nrc);
            tail(stream, event);
            if (event.last) fputs("nbt_dpf survey done\n", stream);
        } else if (event.error && news(event)) {
            fprintf(stream, "nbt_dpf did=%04X skipped=%s nrc=%02X", event.id, event.error, event.nrc);
            tail(stream, event);
        } else if ((event.bytes || event.metric == dpf::fault_count) && !event.error && !(first_ & flag)) {
            first_ |= flag;
            fprintf(stream, "nbt_dpf did=%04X choice=%u bytes=%u raw=%u value=%d reply_ms=%lld", event.id,
                    event.choice, event.bytes, event.raw, event.value, event.elapsed_ms);
            tail(stream, event);
        }
    }

private:
    // what the unit refused of the list and, a few times, the whole reply to check the scales with
    void listed(FILE* stream, const Event& event) {
        const unsigned what = kind(event.id);
        const char* step = what >= kAdd ? "add" : what == kEmpty ? "empty" : "read";
        if (event.error ? !refusedNew(event.id) : what != kRead || lists_ >= kListLines) return;
        if (!event.error) ++lists_;
        fprintf(stream, "nbt_dpf list %s did=%04X %s nrc=%02X", step, event.id & 0xFFFF,
                event.error ? event.error : "answered", event.nrc);
        tail(stream, event);
    }

    bool refusedNew(unsigned id) {
        for (unsigned i = 0; i < kRefusals; ++i) {
            if (refusals_[i] == id) return false;
            if (!refusals_[i]) {
                refusals_[i] = id;
                return true;
            }
        }
        return false;
    }

    // true the first time this identifier of the value is skipped, so the log stays short however long it is refused
    bool news(const Event& event) {
        unsigned* seen = skipped_[event.metric];
        for (unsigned i = 0; i < kSeen; ++i) {
            if (seen[i] == event.id) return false;
            if (!seen[i]) {
                seen[i] = event.id;
                return true;
            }
        }
        return false;
    }

    // the name of the value and the bytes of the frame behind the line, when there are any, and the end of the line
    static void tail(FILE* stream, const Event& event) {
        if (*event.name) fprintf(stream, " name=%s", event.name);
        if (event.size) fprintf(stream, " bytes=%u data=", event.size);
        for (unsigned i = 0; i < event.size && i < kDataBytes; ++i) fprintf(stream, "%02X", event.data[i]);
        fputc('\n', stream);
    }

    dpf::mask_t first_, got_;
    unsigned skipped_[dpf::metric_count][kSeen];
    unsigned refusals_[kRefusals];
    int light_;
    unsigned changes_, lists_;
};
}
#endif
