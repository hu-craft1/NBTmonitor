// SPDX-License-Identifier: GPL-3.0-only
// which start counts as a crash: one that came to the app and did not prove itself, not one the app gave up itself
#undef NDEBUG
#include "platform/idrive/startup_guard.hpp"
#include <assert.h>
#include <stdlib.h>
#include <sys/stat.h>

using namespace page_guard;

static const Paths paths = {".", "armed", "attempt", "attempt.tmp", "disabled", "disabled.tmp",
                            "restarted", "restarted-before", "ram/loaded", "usb0", "usb1"};

static void put(const char* path) {
    const int fd = open(path, O_WRONLY | O_CREAT, 0644);
    assert(fd >= 0 && !close(fd));
}

static bool starts() {
    const char* reason = 0;
    const bool loads = allow(paths, reason);
    puts(reason);
    return loads;
}

static bool proven_starts() {
    const char* reason = 0;
    const bool loads = allow_proven(paths, reason);
    puts(reason);
    return loads;
}

static void boot() { assert(!unlink("ram/loaded")); }

// iDrive's process may be restarted for reasons of its own: that leaves out an app that works until the next boot,
// and only two boots in a row switch it off
static void restarts() {
    assert(!unlink("disabled"));
    boot();
    assert(proven_starts() && !proven_starts() && !proven_starts() && absent("disabled"));
    boot();
    assert(proven_starts());  // the next drive has the app, and this one goes well
    boot();
    assert(proven_starts() && absent("restarted") && absent("restarted-before"));
    assert(!proven_starts() && absent("disabled"));
    boot();
    assert(proven_starts() && !proven_starts() && !absent("disabled"));
    boot();
    assert(!proven_starts());
}

int main() {
    char folder[] = "/tmp/guard-XXXXXX";
    assert(mkdtemp(folder) && !chdir(folder));
    put("armed");
    // the RAM disk is not there yet: this drive goes without the app, the next one does not
    assert(!starts() && absent("attempt") && absent("disabled"));
    assert(!mkdir("ram", 0755));
    assert(starts() && !absent("attempt"));
    // the head unit went down before the proof: that one does count
    assert(!unlink("ram/loaded"));
    assert(!starts() && !absent("disabled"));
    // a second start within the same boot counts too
    assert(!unlink("disabled") && !unlink("attempt") && starts());
    assert(!starts() && !absent("disabled"));
    restarts();
    puts("startup guard passed");
}
