// SPDX-License-Identifier: GPL-3.0-only
// OPTION > Settings: the engine's cylinders and whether drawings move, kept as one line in the app's folder
#ifndef APPS_DPF_PAGE_SETTINGS_HPP
#define APPS_DPF_PAGE_SETTINGS_HPP
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

namespace dpf_page {
// the settings as one number; 0 is what the app comes with: four cylinders and moving drawings
enum { six_cylinders = 1, no_animations = 2 };

// the line is the cylinders and then 1 or 0 for the animations; a missing or unreadable file means 0
inline unsigned load_settings(const char* path) {
    char text[8] = {};
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return 0;
    const ssize_t got = read(fd, text, sizeof text - 1);
    close(fd);
    if (got < 3 || text[1] != ' ') return 0;
    return (text[0] == '6' ? unsigned(six_cylinders) : 0u) | (text[2] == '0' ? unsigned(no_animations) : 0u);
}

// written beside it and renamed, so a power cut leaves the old line or the new one
inline bool save_settings(const char* path, unsigned settings) {
    char temporary[128], text[8];
    const int length = snprintf(text, sizeof text, "%d %d\n", settings & six_cylinders ? 6 : 4,
                                settings & no_animations ? 0 : 1);
    if (snprintf(temporary, sizeof temporary, "%s.tmp", path) >= int(sizeof temporary)) return false;
    unlink(temporary);
    const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = write(fd, text, length) == length && fsync(fd) == 0;
    if (close(fd) != 0 || !written || rename(temporary, path) != 0) {
        unlink(temporary);
        return false;
    }
    return true;
}
}
#endif
