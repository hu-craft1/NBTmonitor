// SPDX-License-Identifier: GPL-3.0-only
// the names of fault codes with a list of them, built and run by test_fault_texts.py
#include "apps/dpf/page/texts.hpp"
#include <assert.h>
#include <stdio.h>

using namespace dpf_page;

int main() {
    assert(!strcmp(fault_name(0x000100), "Short name"));
    assert(!strcmp(fault_name(0x000400), "Quote \" and \\ and ?\?="));
    // every code of the list is found, and one it lacks keeps its built-in name, or none
    for (unsigned i = 0; i < sizeof fault_texts / sizeof *fault_texts; ++i)
        assert(listed_name(fault_texts[i].code) == fault_texts[i].text);
    assert(!listed_name(0) && !listed_name(0xFFFFFF));
    assert(!strcmp(fault_name(0x245700), "DPF heavily loaded, high back pressure"));
    assert(!strcmp(fault_name(0x999999), "No short text for this code"));

    dpf::Faults faults;
    faults.stamp_ms = 100;
    faults.count = 2;
    faults.code[0] = 0x00010008;
    faults.code[1] = 0x00040008;
    Texts texts;
    Scene scene;
    texts.compose(faults_page, scene, faults, 0);
    assert(!strcmp(texts.at(entry_texts - entry_texts), "000100   Short name"));
    assert(!strncmp(texts.at(entry_texts + 1 - entry_texts), "000400   Quote", 14));
    puts("fault names from a list passed");
}
