// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// one link to the head unit: commands with their input, output and exit code
package ro.hucraft.nbtmonitor.core;

public interface Session {
    final class Answer {
        public final int code;
        public final byte[] out;
        public final byte[] err;

        public Answer(int code, byte[] out, byte[] err) {
            this.code = code;
            this.out = out;
            this.err = err;
        }
    }

    Answer run(String command, byte[] input, int seconds, int limit) throws UserError;

    boolean alive();

    void close();

    // the phone's address on this link, so that a restart is sent through the same cable
    String localAddress();
}
