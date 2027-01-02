// SPDX-License-Identifier: GPL-3.0-only
// the uninstall asked for in the car: marked then, carried out by the next start before anything of the app is used
#ifndef PLATFORM_IDRIVE_REMOVAL_HPP
#define PLATFORM_IDRIVE_REMOVAL_HPP
#include "platform/idrive/startup_guard.hpp"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace page_removal {
// the app's folder, the manifest that makes iDrive load it and the mark that asks for the removal
struct Paths {
    const char *folder, *manifest, *mark, *mark_tmp;
};

inline bool asked(const Paths& paths) { return access(paths.mark, F_OK) == 0; }

// one pass over the folder's files, true when it removed one
inline bool sweep(const char* folder) {
    DIR* listing = opendir(folder);
    if (!listing) return false;
    bool removed = false;
    while (const dirent* entry = readdir(listing)) {
        char path[256];
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        if (snprintf(path, sizeof path, "%s/%s", folder, entry->d_name) >= int(sizeof path)) continue;
        if (unlink(path) == 0) removed = true;
    }
    closedir(listing);
    return removed;
}

// the manifest goes first: from then on iDrive leaves the folder alone, also after a power cut. a link in place of
// the folder is not followed. false when the folder is still there
inline bool erase(const Paths& paths) {
    struct stat folder;
    if (lstat(paths.folder, &folder) != 0 || !S_ISDIR(folder.st_mode)) return false;
    if (unlink(paths.manifest) != 0 && errno != ENOENT) return false;
    page_guard::sync_directory(paths.folder);
    for (unsigned pass = 0; pass < 4 && sweep(paths.folder); ++pass) {}
    return rmdir(paths.folder) == 0;
}
}
#endif
