// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the file operations NBTmonitor needs on the head unit, with programs its /bin has
package ro.hucraft.nbtmonitor.core;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

// paths are the fixed ones of App: none holds a quote or comes from what a person typed
public final class Unit {
    private static final int LARGE = 64 * 1024 * 1024;
    private static final int USUAL = 8 * 1024 * 1024;
    private static final byte[] NOTHING = new byte[0];
    private static final Pattern SUM = Pattern.compile("^\\s*(\\d+)\\s+(\\d+)\\s");

    private final Session session;

    public Unit(Session session) {
        this.session = session;
    }

    byte[] run(String command) throws UserError {
        return run(command, NOTHING, 60, USUAL);
    }

    private byte[] run(String command, byte[] input, int seconds, int limit) throws UserError {
        Session.Answer answer = session.run(command, input, seconds, limit);
        if (answer.code != 0) {
            throw new UserError("A command failed on the head unit (" + answer.code + "): " + command + "\n"
                + new String(answer.err, StandardCharsets.UTF_8));
        }
        return answer.out;
    }

    boolean is(String flag, String path) throws UserError {
        int code = session.run("test " + flag + " '" + path + "'", NOTHING, 60, USUAL).code;
        if (code != 0 && code != 1) throw new UserError("Cannot check on the head unit: " + path);
        return code == 0;
    }

    boolean exists(String path) throws UserError {
        return is("-e", path);
    }

    void remove(String path) throws UserError {
        run("rm -f '" + path + "'");
    }

    void touch(String path) throws UserError {
        run("touch '" + path + "'");
    }

    // written aside, read back and compared, and only then given its name
    void write(String path, byte[] data, String mode) throws UserError {
        String aside = path + ".tmp";
        remove(aside);
        run("cat > '" + aside + "'", data, 120, USUAL);
        if (!Arrays.equals(run("cat '" + aside + "'", NOTHING, 120, USUAL), data)) {
            remove(aside);
            throw new UserError("The copy did not arrive whole: " + path);
        }
        run("chmod " + mode + " '" + aside + "' && mv '" + aside + "' '" + path + "'");
    }

    // {checksum, size}, or null when there is no such file
    private long[] checksum(String path) throws UserError {
        Session.Answer answer = session.run("cksum '" + path + "'", NOTHING, 120, USUAL);
        Matcher found = SUM.matcher(new String(answer.out, StandardCharsets.ISO_8859_1));
        if (answer.code != 0 || !found.find()) return null;
        return new long[] {Long.parseLong(found.group(1)), Long.parseLong(found.group(2))};
    }

    boolean holds(String path, byte[] data) throws UserError {
        long[] found = checksum(path);
        return found != null && found[1] == data.length && found[0] == Cksum.of(data);
    }

    // a whole file of the head unit, such as one of its libraries, proven complete by its checksum
    byte[] fetch(String path) throws UserError {
        long[] expected = checksum(path);
        if (expected == null || expected[1] > LARGE) throw new UserError("Cannot read from the head unit: " + path);
        for (int attempt = 0; attempt < 3; attempt++) {
            byte[] data = run("cat '" + path + "'", NOTHING, 300, LARGE);
            if (data.length == expected[1] && Cksum.of(data) == expected[0]) return data;
        }
        throw new UserError("The file did not arrive whole from the head unit: " + path);
    }

    // a log, or null when there is none; a link in its place is not followed
    byte[] text(String path) throws UserError {
        if (is("-L", path) || !is("-f", path)) return null;
        return run("cat '" + path + "'");
    }
}
