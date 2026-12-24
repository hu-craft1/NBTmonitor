// SPDX-License-Identifier: GPL-3.0-only
// monotonic timestamps, the reader lock, the page's demand and the record the reader publishes
#ifndef APPS_DPF_READER_FILES_HPP
#define APPS_DPF_READER_FILES_HPP
#include "apps/dpf/ram_files.h"
#include "apps/dpf/reader/session.hpp"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

namespace dpf_reader {
// what demand() returns besides a mask of metrics, none of which uses the highest bit
const dpf::mask_t kIdle = 0, kInvalid = dpf::mask_t(1) << 63;

inline long long nowMs() {
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time)) return -1;
    return (long long)time.tv_sec * 1000 + time.tv_nsec / 1000000;
}

// every reader of the head unit takes this lock; the process lock ends with any fd of the same inode
inline bool lockOnce() {
    const int fd = open(RAM3_DPF_LOCK, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return false;
    struct flock lock;
    memset(&lock, 0, sizeof lock);
    lock.l_type = F_WRLCK;
    if (fcntl(fd, F_SETLK, &lock) != -1) return true;
    close(fd);
    return false;
}

// another page's reader may hold the lock for its idle time after that page closed
inline bool lockReader(long long wait_ms) {
    const long long until_ms = nowMs() + wait_ms;
    while (!lockOnce()) {
        if (nowMs() >= until_ms) return false;
        usleep(250000);
    }
    return true;
}

// the metrics the page asks for now: kIdle when the line is old, kInvalid when it is not a demand
inline dpf::mask_t demand(long long now_ms) {
    const int fd = open(RAM3_DPF_DEMAND, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return errno == ENOENT ? kIdle : kInvalid;
    char data[48];
    struct stat s;
    const bool owned = fstat(fd, &s) == 0 && S_ISREG(s.st_mode) && s.st_uid == geteuid();
    const ssize_t size = owned ? read(fd, data, sizeof data - 1) : -1;
    if (close(fd) != 0 || size <= 0 || size != s.st_size) return kInvalid;
    data[size] = 0;
    uint64_t stamp_ms;
    dpf::mask_t mask;
    if (now_ms < 0 || !dpf::parse_demand(data, stamp_ms, mask) || stamp_ms > uint64_t(now_ms)) return kInvalid;
    return uint64_t(now_ms) - stamp_ms < uint64_t(kFreshMs) ? mask : kIdle;
}

// the survey is logged once per boot: the marker lives in RAM and goes with the next restart, as the log does
inline bool wasSurveyed() { return access(RAM3_DPF_SURVEYED, F_OK) == 0; }

inline void markSurveyed() {
    const int fd = open(RAM3_DPF_SURVEYED, O_WRONLY | O_CREAT, 0644);
    if (fd >= 0) close(fd);
}

inline bool erase(const char* path) { return unlink(path) == 0 || errno == ENOENT; }

inline bool clearSamples() {
    const bool removed = erase(RAM3_DPF_RECORD) && erase(RAM3_DPF_FAULTS);
    return erase(RAM3_DPF_RECORD ".new") && removed;
}

// true once for each confirmed request of the page; an old line, or one that cannot be removed, does nothing
inline bool clearAsked(long long now_ms) {
    const int fd = open(RAM3_DPF_CLEAR, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return false;
    char data[32];
    const ssize_t size = read(fd, data, sizeof data - 1);
    close(fd);
    if (unlink(RAM3_DPF_CLEAR) != 0 || size <= 0 || now_ms < 0) return false;
    data[size] = 0;
    uint64_t stamp_ms;
    return dpf::parse_clear(data, stamp_ms) && stamp_ms <= uint64_t(now_ms) &&
           uint64_t(now_ms) - stamp_ms < uint64_t(kClearFreshMs);
}

// a whole new file takes the old one's place, so the page never reads half a line
inline bool replace(const char* path, const char* temporary, const char* line, int size) {
    if (size <= 0) return false;
    const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = write(fd, line, size) == size;
    return close(fd) == 0 && written && rename(temporary, path) == 0;
}

inline bool publish(const Samples& samples) {
    char line[dpf::record_bytes];
    if (!replace(RAM3_DPF_RECORD, RAM3_DPF_RECORD ".new", line, samples.format(line, sizeof line))) return false;
    if (!samples.faults.stamp_ms) return erase(RAM3_DPF_FAULTS);
    char list[dpf::faults_bytes];
    const int size = dpf::format_faults(list, sizeof list, samples.faults);
    return replace(RAM3_DPF_FAULTS, RAM3_DPF_FAULTS ".new", list, size);
}
}
#endif
