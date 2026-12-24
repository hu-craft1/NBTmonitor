// SPDX-License-Identifier: GPL-3.0-only
// readings made up for the text tests of the pages
#ifndef APPS_DPF_PAGE_TEST_READINGS_HOST_HPP
#define APPS_DPF_PAGE_TEST_READINGS_HOST_HPP
#include "apps/dpf/page/texts.hpp"
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>

using namespace dpf_page;

// the readings of a visit that got these figures and no others
inline Values history(const int (*figures)[2], unsigned count) {
    dpf::Sample samples[dpf::metric_count] = {};
    for (unsigned i = 0; i < count; ++i) {
        samples[figures[i][0]].stamp_ms = 2000;
        samples[figures[i][0]].value = figures[i][1];
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const int fd = open("dpf-screens-record", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && !close(fd));
    Values v;
    v.read(1000, "dpf-screens-record");
    v.read(2100, "dpf-screens-record");
    unlink("dpf-screens-record");
    return v;
}
#endif
