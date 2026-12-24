// SPDX-License-Identifier: GPL-3.0-only
// the optional table file: one line per metric, either "name off" or "name did[/did[/did]] width signed mul add"
#ifndef APPS_DPF_READER_PROFILE_HPP
#define APPS_DPF_READER_PROFILE_HPP
#include "apps/dpf/reader/table.hpp"
#include <errno.h>
#include <stdlib.h>

namespace dpf_reader {
inline bool hex_id(const char* text, unsigned& out) {
    if (!text || !*text || strlen(text) > 4 || strspn(text, "0123456789abcdefABCDEF") != strlen(text)) return false;
    out = (unsigned)strtoul(text, NULL, 16);
    return out != 0;
}

// up to three identifiers of one value, tried in this order
inline bool hex_ids(const char* text, unsigned* ids) {
    for (unsigned i = 0; i < 3; ++i) {
        const char* end = strchr(text, '/');
        char part[8];
        const size_t size = end ? size_t(end - text) : strlen(text);
        if (size >= sizeof part) return false;
        memcpy(part, text, size);
        part[size] = 0;
        if (!hex_id(part, ids[i])) return false;
        for (unsigned j = 0; j < i; ++j)
            if (ids[j] == ids[i]) return false;
        if (!end) {
            for (unsigned j = i + 1; j < 3; ++j) ids[j] = 0;
            return true;
        }
        text = end + 1;
    }
    return false;
}

inline bool real(const char* text, double low, double high, double& out) {
    char* end;
    out = strtod(text, &end);
    return end != text && !*end && out >= low && out <= high;
}

inline bool parse_fields(char** fields, unsigned count, Spec& spec) {
    if (count == 2 && !strcmp(fields[1], "off")) {
        spec.did = spec.spare[0] = spec.spare[1] = 0;
        return true;
    }
    double sign;
    unsigned ids[3];
    if (count != 6 || !hex_ids(fields[1], ids) || !real(fields[3], 0, 1, sign)) return false;
    const unsigned width = (unsigned)atoi(fields[2]);
    if ((width != 1 && width != 2 && width != 4) || strlen(fields[2]) != 1) return false;
    if (!real(fields[4], 0.000001, 1000, spec.mul) || !real(fields[5], -100000, 100000, spec.add)) return false;
    spec.did = ids[0];
    spec.spare[0] = ids[1];
    spec.spare[1] = ids[2];
    spec.width = width;
    spec.is_signed = sign != 0;
    return true;
}

inline bool parse_line(char* line, Table& table, unsigned& seen) {
    char* fields[7];
    unsigned count = 0;
    if (char* comment = strchr(line, '#')) *comment = 0;
    for (char* f = strtok(line, " \t\r\n"); f; f = strtok(NULL, " \t\r\n")) {
        if (count == 6) return false;
        fields[count++] = f;
    }
    if (!count) return true;
    for (unsigned i = 0; i < dpf::metric_count; ++i) {
        if (strcmp(fields[0], table.at[i].name)) continue;
        if (seen & dpf::bit(i)) return false;
        seen |= dpf::bit(i);
        return parse_fields(fields, count, table.at[i]);
    }
    return false;
}

// no file keeps the defaults; a file that does not parse stops the reader rather than show wrong values
inline bool load_table(const char* path, Table& table) {
    FILE* file = fopen(path, "r");
    if (!file) return errno == ENOENT;
    Table parsed;
    unsigned seen = 0;
    char line[160];
    bool ok = true;
    while (ok && fgets(line, sizeof line, file)) ok = strchr(line, '\n') && parse_line(line, parsed, seen);
    ok = ok && !ferror(file);
    fclose(file);
    if (ok) table = parsed;
    return ok;
}
}
#endif
