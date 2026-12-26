// SPDX-License-Identifier: GPL-3.0-only
// a demand for any metric alone, or for all of them, is read as written
#include "apps/dpf/ram_files.h"
#undef RAM3_DPF_DEMAND
#define RAM3_DPF_DEMAND "dpf-demand"
#include "apps/dpf/reader/files.hpp"
#include <assert.h>
#include <stdio.h>

namespace {
void ask(dpf::mask_t mask, uint64_t ms) {
    char line[48];
    const int size = dpf::format_demand(line, sizeof line, ms, mask);
    const int fd = open(RAM3_DPF_DEMAND, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && close(fd) == 0);
}
}

int main() {
    using namespace dpf_reader;
    dpf::mask_t mask;
    for (unsigned i = 0; i <= dpf::metric_count; ++i) {
        const dpf::mask_t wanted = i < dpf::metric_count ? dpf::bit(i) : dpf::all_metrics;
        ask(wanted, 1000);
        assert(demand(1001, mask) && mask == wanted);
    }
    assert(demand(1000 + kFreshMs, mask) && mask == kIdle);
    unlink(RAM3_DPF_DEMAND);
    assert(demand(1001, mask) && mask == kIdle);
    puts("DPF demand checks passed");
}
