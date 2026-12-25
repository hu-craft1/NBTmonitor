// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the names a 32-bit x86 library offers and the names it needs, from its dynamic symbol table
package ro.hucraft.nbtmonitor.core;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.HashSet;
import java.util.Set;

public final class Elf {
    private static final int SHT_DYNSYM = 11;

    public final Set<String> needs = new HashSet<>();
    public final Set<String> offers = new HashSet<>();

    public static Elf read(byte[] data) throws UserError {
        try {
            Elf elf = new Elf();
            elf.parse(ByteBuffer.wrap(data).order(ByteOrder.LITTLE_ENDIAN), data);
            return elf;
        } catch (IndexOutOfBoundsException | IllegalArgumentException error) {
            throw new UserError("A library is not readable: " + error.getMessage());
        }
    }

    // a section is {type, offset, length, link}
    private static int[][] sections(ByteBuffer in, byte[] data) {
        if (data.length < 52 || data[0] != 0x7f || data[1] != 'E' || data[2] != 'L' || data[3] != 'F'
                || data[4] != 1 || data[5] != 1) {
            throw new IllegalArgumentException("not a 32-bit ELF file");
        }
        int table = in.getInt(32);
        int size = in.getShort(46) & 0xffff;
        int count = in.getShort(48) & 0xffff;
        if (table <= 0 || size != 40 || table + (long) count * size > data.length) {
            throw new IllegalArgumentException("no section table");
        }
        int[][] sections = new int[count][];
        for (int i = 0; i < count; i++) {
            int head = table + i * size;
            sections[i] = new int[] {in.getInt(head + 4), in.getInt(head + 16), in.getInt(head + 20),
                in.getInt(head + 24)};
        }
        return sections;
    }

    private void parse(ByteBuffer in, byte[] data) {
        int[][] sections = sections(in, data);
        int[] symbols = null;
        for (int[] section : sections) if (symbols == null && section[0] == SHT_DYNSYM) symbols = section;
        if (symbols == null) throw new IllegalArgumentException("no dynamic symbols");
        int[] strings = sections[symbols[3]];
        if (symbols[1] + (long) symbols[2] > data.length || strings[1] + (long) strings[2] > data.length) {
            throw new IllegalArgumentException("no dynamic symbols");
        }
        for (int entry = symbols[1]; entry + 16 <= symbols[1] + symbols[2]; entry += 16) {
            int start = in.getInt(entry);
            int binding = (data[entry + 12] & 255) >> 4;
            // only global and weak names take part in linking
            if (start == 0 || (binding != 1 && binding != 2)) continue;
            String name = name(data, strings[1] + start, strings[1] + strings[2]);
            int hidden = data[entry + 13] & 3;
            if (in.getShort(entry + 14) == 0) needs.add(name);
            else if (hidden == 0 || hidden == 3) offers.add(name);
        }
    }

    private static String name(byte[] data, int from, int end) {
        int to = from;
        while (to < end && data[to] != 0) to++;
        return new String(data, from, to - from, StandardCharsets.ISO_8859_1);
    }
}
