// SPDX-License-Identifier: GPL-3.0-only
// OPTION > Settings: the cylinders of the engine, kept as one line in the app's folder
#ifndef APPS_DPF_PAGE_CYLINDERS_HPP
#define APPS_DPF_PAGE_CYLINDERS_HPP
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

namespace dpf_page {
// a missing or unreadable file means four
inline unsigned load_cylinders(const char* path) {
    char text[4] = {};
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return 4;
    const ssize_t got = read(fd, text, sizeof text - 1);
    close(fd);
    return got > 0 && text[0] == '6' && (text[1] == '\n' || !text[1]) ? 6 : 4;
}

// written beside it and renamed, so a power cut leaves the old choice or the new one
inline bool save_cylinders(const char* path, unsigned cylinders) {
    char temporary[128], text[8];
    const int length = snprintf(text, sizeof text, "%u\n", cylinders);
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
