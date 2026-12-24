// SPDX-License-Identifier: GPL-3.0-only
// DPF metric reader process
#include "apps/dpf/home.h"
#include "apps/dpf/reader/files.hpp"
#include "apps/dpf/reader/profile.hpp"
#include "apps/dpf/reader/transport.hpp"
#include "apps/dpf/reader/diagnostics.hpp"

namespace dpf_reader {
namespace {
volatile sig_atomic_t stopping = 0;

void stop(int) { stopping = 1; }

bool setup() {
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = &stop;
    if (sigemptyset(&action.sa_mask) || sigaction(SIGTERM, &action, NULL) || sigaction(SIGINT, &action, NULL) ||
        signal(SIGPIPE, SIG_IGN) == SIG_ERR) return false;
    // the MOST client prints to stdout; only the diagnostics on stderr belong in the log
    const int sink = open("/dev/null", O_WRONLY);
    if (sink < 0) return false;
    const bool ok = dup2(sink, STDOUT_FILENO) >= 0;
    if (sink != STDOUT_FILENO) close(sink);
    return ok;
}

Status run(Transport& tunnel, const Table& table) {
    const long long begun_ms = nowMs();
    long long wanted_ms = begun_ms;
    Samples samples;
    Diagnostics diagnostics;
    bool started = false, active = false, shown = false;
    dpf::mask_t asked = kIdle;
    while (!stopping) {
        const long long now_ms = nowMs();
        const dpf::mask_t mask = demand(now_ms);
        if (mask == kInvalid || now_ms < wanted_ms) {
            fprintf(stderr, "nbt_dpf invalid demand or clock\n");
            return kLocal;
        }
        const bool want = mask != kIdle;
        if (want && mask != asked) {
            asked = mask;
            fprintf(stderr, "nbt_dpf page asks mask=%llX\n", asked);
        }
        if (want) {
            wanted_ms = now_ms;
            if (!started && !tunnel.start(&stopping)) return kLink;
            started = true;
        } else if (active) {
            samples = Samples();
            if (!clearSamples()) return kLocal;
        }
        active = want;
        if (started && want && clearAsked(now_ms)) tunnel.clear();
        if (started) {
            Event event;
            bool updated;
            const bool trimmed = samples.retain(mask);
            const Status status = tunnel.poll(mask, samples, updated, event);
            if (status != kOk || updated) diagnostics.log(stderr, event, status);
            if (status != kOk) return status;
            if (updated) diagnostics.arrived(stderr, table, samples);
            if (!shown && samples.any()) {
                shown = true;
                fprintf(stderr, "nbt_dpf first value after %lld ms\n", nowMs() - begun_ms);
            }
            if (want && (trimmed || updated) && !publish(samples)) return kLocal;
        }
        if (!want && now_ms - wanted_ms >= kIdleMs) return kOk;
        usleep(want ? 10000 : 25000);
    }
    return kOk;
}
}
}

int main(int argc, char**) {
    using namespace dpf_reader;
    if (argc != 1) return kUsage;
    static Table table;
    if (!setup() || !load_table(DPF_TABLE, table)) return kUsage;
    if (!lockReader(kLockWaitMs)) { fprintf(stderr, "nbt_dpf reader lock unavailable\n"); return kLocked; }
    fputs("nbt_dpf start build=29\n", stderr);
    // the survey of further values was read on the car: it stays off, so it costs no requests
    static Transport tunnel(table, false);
    Status status = clearSamples() ? run(tunnel, table) : kLocal;
    stopping = 1;
    if (!clearSamples()) status = kLocal;
    fprintf(stderr, "nbt_dpf exit=%d\n", int(status));
    // DSI retains callbacks until process exit
    _exit(status);
}
