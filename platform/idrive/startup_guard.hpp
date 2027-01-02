// SPDX-License-Identifier: GPL-3.0-only
// file markers for page startup and proof
#ifndef PLATFORM_IDRIVE_STARTUP_GUARD_HPP
#define PLATFORM_IDRIVE_STARTUP_GUARD_HPP

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

namespace page_guard {
struct Paths {
    const char *directory, *armed, *attempt, *attempt_tmp, *disabled, *disabled_tmp;
    const char *restarted, *restarted_before;  // a proven app was started twice in this boot, in the one before
    const char *loaded, *usb0, *usb1;
};

inline bool absent(const char* path) {
    return access(path, F_OK) == -1 && errno == ENOENT;
}

inline void sync_directory(const char* directory) {
    const int fd = open(directory, O_RDONLY);
    if (fd >= 0) {
        fsync(fd);
        close(fd);
    }
}

inline bool mark(const char* directory, const char* path, const char* temporary) {
    // a temporary left by a power cut must not block every later start
    unlink(temporary);
    const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = write(fd, "1\n", 2) == 2 && fsync(fd) == 0;
    const bool closed = close(fd) == 0;
    if (written && closed && rename(temporary, path) == 0) {
        sync_directory(directory);
        // the final name must be on the flash too, not only the temporary's contents
        const int final_fd = open(path, O_WRONLY);
        if (final_fd >= 0) {
            const bool synced = fsync(final_fd) == 0;
            if (close(final_fd) == 0 && synced) return true;
        }
        return false;
    }
    unlink(temporary);
    return false;
}

// for a start that never came to the app: the next one must not take it for a crash
inline void forget(const Paths& paths) {
    unlink(paths.attempt);
    sync_directory(paths.directory);
}

inline bool allow(const Paths& paths, const char*& decision) {
    if (!absent(paths.usb0) || !absent(paths.usb1)) {
        decision = "skip: USB disable";
        return false;
    }
    if (!absent(paths.disabled)) {
        decision = "skip: disabled";
        return false;
    }
    const bool same_boot = !absent(paths.loaded);
    if (same_boot || !absent(paths.attempt)) {
        const bool disabled = mark(paths.directory, paths.disabled, paths.disabled_tmp);
        if (same_boot) decision = disabled ? "skip: same-boot restart; disabled" :
                                             "skip: same-boot restart; disabled write failed";
        else decision = disabled ? "skip: unproven attempt; disabled" :
                                  "skip: unproven attempt; disabled write failed";
    } else if (access(paths.armed, F_OK) != 0) decision = "skip: not armed";
    else if (!mark(paths.directory, paths.attempt, paths.attempt_tmp)) {
        decision = "skip: attempt write failed";
        forget(paths);
    } else {
        const int fd = open(paths.loaded, O_WRONLY | O_CREAT | O_EXCL, 0644);
        if (fd >= 0 && close(fd) == 0) {
            decision = "load: attempt recorded";
            return true;
        }
        decision = "skip: RAM mark write failed";
        forget(paths);
    }
    return false;
}

// a second start within a boot leaves a proven app out until the next one. it need not be the app's fault, so only
// two such boots in a row switch it off
inline const char* restarted_again(const Paths& paths) {
    const bool twice = !absent(paths.restarted_before);
    const bool kept = mark(paths.directory, twice ? paths.disabled : paths.restarted, paths.disabled_tmp);
    if (!twice) return kept ? "skip: same-boot restart" : "skip: same-boot restart; mark write failed";
    return kept ? "skip: same-boot restart twice; disabled" : "skip: same-boot restart twice; disabled write failed";
}

// the first start of a boot: a restart marked in the boot before is that one's now, an older one is forgotten
inline void new_boot(const Paths& paths) {
    if (absent(paths.restarted_before) && absent(paths.restarted)) return;
    if (rename(paths.restarted, paths.restarted_before) != 0) unlink(paths.restarted_before);
    sync_directory(paths.directory);
}

// A start that was proven once is only watched within one boot, so it writes nothing to flash.
inline bool allow_proven(const Paths& paths, const char*& decision) {
    if (!absent(paths.usb0) || !absent(paths.usb1)) decision = "skip: USB disable";
    else if (!absent(paths.disabled)) decision = "skip: disabled";
    else if (!absent(paths.loaded)) decision = restarted_again(paths);
    else if (access(paths.armed, F_OK) != 0) decision = "skip: not armed";
    else {
        const int fd = open(paths.loaded, O_WRONLY | O_CREAT | O_EXCL, 0644);
        if (fd >= 0 && close(fd) == 0) {
            new_boot(paths);
            decision = "load: proven earlier";
            return true;
        }
        decision = "skip: RAM mark write failed";
    }
    return false;
}

inline bool prove(const Paths& paths) {
    if (unlink(paths.attempt) != 0) return false;
    sync_directory(paths.directory);
    return true;
}
}
#endif
