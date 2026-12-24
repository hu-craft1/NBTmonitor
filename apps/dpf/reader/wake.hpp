// SPDX-License-Identifier: GPL-3.0-only
// what is asked when the control unit refuses every value: its extended session for a moment, then the default one
#ifndef APPS_DPF_READER_WAKE_HPP
#define APPS_DPF_READER_WAKE_HPP

namespace dpf_reader {
// a request number is an identifier, or above 0xFFFF another service: a session mode, the fault codes,
// their clearing; its top byte is the control unit's diagnostic address, zero for the engine's
enum { kSessionBase = 0x10000, kExtended = kSessionBase | 3, kDefault = kSessionBase | 1 };
enum { kReadFaults = 0x20000, kClearFaults = 0x30000 };
// the engine unit's two lists of values, F302 and F303: emptied, filled by the identifier added to kAddList (the
// second one's kind is one more), then read under their own identifiers
enum { kListId = 0xF302, kEmptyList = 0x40000 | kListId, kAddList = 0x50000 };
enum { kRead = 0, kSession = 1, kFaultList = 2, kClear = 3, kEmpty = 4, kAdd = 5 };
enum { kEngineEcu = 0x12, kGearEcu = 0x18, kTyreEcu = 0x20, kBodyEcu = 0x72 };
inline unsigned kind(unsigned did) { return (did >> 16) & 0xFF; }
inline unsigned address(unsigned did) { return did >> 24 ? did >> 24 : unsigned(kEngineEcu); }

// the session in use (F186) and the soot under both identifiers show in the log what the extended session changed
static const unsigned kWake[] = {kExtended, 0xF186, 0x44BE, 0x03EA, kDefault, 0xF186};
enum { kWakes = sizeof kWake / sizeof *kWake, kRounds = 3, kDataBytes = 180 };  // a whole list of fault codes
}
#endif
