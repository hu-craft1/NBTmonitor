// SPDX-License-Identifier: GPL-3.0-only
// the uninstall asked for in the car: the folder goes as a whole, and nothing outside it
#include "platform/idrive/removal.hpp"
#include <assert.h>
#include <fcntl.h>
#include <stdlib.h>

using namespace page_removal;

static const Paths paths = {"app", "app/Dpf.manifest", "app/uninstall", "app/uninstall.tmp"};

static void put(const char* path) {
    const int fd = open(path, O_WRONLY | O_CREAT, 0644);
    assert(fd >= 0 && !close(fd));
}
static bool there(const char* path) { return access(path, F_OK) == 0; }

static void installed() {
    assert(!mkdir("app", 0755));
    const char* const names[] = {"app/Dpf.manifest", "app/libDpf.so", "app/armed", "app/cleared-faults", "app/notes"};
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; ++i) put(names[i]);
}

int main() {
    char folder[] = "/tmp/removal-XXXXXX";
    assert(mkdtemp(folder) && !chdir(folder));
    put("outside");
    installed();
    assert(!asked(paths) && page_guard::mark(paths.folder, paths.mark, paths.mark_tmp) && asked(paths));
    assert(!symlink("../outside", "app/link"));  // a link goes, what it points at stays
    assert(erase(paths) && !there("app") && there("outside"));
    // with a manifest that does not go, nothing else is touched
    installed();
    assert(!unlink("app/Dpf.manifest") && !mkdir("app/Dpf.manifest", 0755));
    assert(!erase(paths) && there("app/libDpf.so") && there("app/armed"));
    assert(!rmdir("app/Dpf.manifest") && erase(paths) && !there("app"));
    // a link in place of the folder is not followed
    assert(!mkdir("other", 0755));
    put("other/kept");
    assert(!symlink("other", "app") && !erase(paths) && there("other/kept"));
    assert(!unlink("app") && !unlink("other/kept") && !rmdir("other") && !unlink("outside"));
    assert(!chdir("/") && !rmdir(folder));
    puts("uninstall checks passed");
}
