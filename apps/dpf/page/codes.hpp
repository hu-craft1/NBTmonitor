// SPDX-License-Identifier: GPL-3.0-only
// the fault codes the reader published, and the request to clear them that the driver confirmed
#ifndef APPS_DPF_PAGE_CODES_HPP
#define APPS_DPF_PAGE_CODES_HPP
#include "apps/dpf/faults.hpp"
#include "apps/dpf/ram_files.h"
#include <fcntl.h>
#include <unistd.h>

namespace dpf_page {
enum { faults_age_ms = 15000 };

// the list read during this visit, or an empty one with no stamp while there is none
inline dpf::Faults read_faults(uint64_t since_ms, uint64_t ms, const char* path = RAM3_DPF_FAULTS) {
    char line[dpf::faults_bytes];
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    ssize_t size = fd < 0 ? -1 : ::read(fd, line, sizeof line - 1);
    if (fd >= 0) close(fd);
    line[size > 0 ? size : 0] = 0;
    dpf::Faults list;
    if (size <= 0 || !dpf::parse_faults(line, list) || list.stamp_ms < since_ms || list.stamp_ms > ms ||
        ms - list.stamp_ms >= uint64_t(faults_age_ms)) return dpf::Faults();
    return list;
}

// the reader takes this line away and clears the codes once
inline void write_clear(uint64_t ms, const char* path = RAM3_DPF_CLEAR) {
    char line[32], temporary[96];
    const int size = dpf::format_clear(line, sizeof line, ms);
    if (size <= 0 || snprintf(temporary, sizeof temporary, "%s.new", path) >= int(sizeof temporary)) return;
    const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return;
    const bool written = write(fd, line, size) == size;
    if (close(fd) != 0 || !written || rename(temporary, path) != 0) unlink(temporary);
}
}
#endif
