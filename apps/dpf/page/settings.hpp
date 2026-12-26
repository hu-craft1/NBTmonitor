// SPDX-License-Identifier: GPL-3.0-only
// two one-line files of the app's folder: the cylinders the installer wrote and OPTION > Animations, kept here
#ifndef APPS_DPF_PAGE_SETTINGS_HPP
#define APPS_DPF_PAGE_SETTINGS_HPP
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

namespace dpf_page {
// the one character of such a line, 0 when the file is missing or says anything else
inline char kept(const char* path) {
    char text[4] = {};
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return 0;
    const ssize_t got = read(fd, text, sizeof text - 1);
    close(fd);
    return got > 0 && (text[1] == '\n' || !text[1]) ? text[0] : 0;
}

inline unsigned load_cylinders(const char* path) { return kept(path) == '6' ? 6 : 4; }
inline bool load_animations(const char* path) { return kept(path) != '0'; }

// written beside it and renamed, so a power cut leaves the old choice or the new one
inline bool save_animations(const char* path, bool on) {
    char temporary[128];
    if (snprintf(temporary, sizeof temporary, "%s.tmp", path) >= int(sizeof temporary)) return false;
    unlink(temporary);
    const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = write(fd, on ? "1\n" : "0\n", 2) == 2 && fsync(fd) == 0;
    if (close(fd) != 0 || !written || rename(temporary, path) != 0) {
        unlink(temporary);
        return false;
    }
    return true;
}
}
#endif
