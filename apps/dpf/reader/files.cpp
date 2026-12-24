// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the DPF copy of the Sport reader shares with the page; the lock is the one every reader takes
#include "apps/dpf/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_DPF_LOCK, RAM3_DPF_WANT, RAM3_DPF_DID, RAM3_DPF_DID ".new"};
