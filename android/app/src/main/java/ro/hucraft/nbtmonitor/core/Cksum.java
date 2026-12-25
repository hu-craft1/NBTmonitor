// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the checksum of the head unit's cksum program: the POSIX CRC-32 of the data followed by its length
package ro.hucraft.nbtmonitor.core;

public final class Cksum {
    private static final int[] TABLE = new int[256];

    static {
        for (int b = 0; b < 256; b++) {
            int value = b << 24;
            for (int bit = 0; bit < 8; bit++) value = (value << 1) ^ ((value & 0x80000000) != 0 ? 0x04c11db7 : 0);
            TABLE[b] = value;
        }
    }

    private Cksum() {
    }

    private static int step(int crc, int b) {
        return (crc << 8) ^ TABLE[((crc >>> 24) ^ b) & 255];
    }

    public static long of(byte[] data) {
        int crc = 0;
        for (byte b : data) crc = step(crc, b & 255);
        for (long size = data.length; size > 0; size /= 256) crc = step(crc, (int) (size & 255));
        return ~crc & 0xffffffffL;
    }
}
