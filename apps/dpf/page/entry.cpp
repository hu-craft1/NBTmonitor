// SPDX-License-Identifier: GPL-3.0-only
// the DPF plugin: the Sport page with the DPF screen and its files
#include "apps/dpf/home.h"
#include "apps/dpf/page/dpf.hpp"
#include "apps/dpf/ram_files.h"

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(DPF_HOME, "libDpf.so", "Dpf.manifest",
    RAM3_DPF_WANT, RAM3_DPF_DID, RAM3_DPF_LOADED, RAM3_DPF_PAGE_LOG, RAM3_DPF_READER_LOG, "DPF");

extern "C" {
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "Dpf", "NBT-Project", sport_page::create<sport_page::Dpf>, sport_page::destroy};
}
