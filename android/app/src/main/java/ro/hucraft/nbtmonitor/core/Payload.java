// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the files of one build, checked against the list the build wrote next to them
package ro.hucraft.nbtmonitor.core;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import org.json.JSONException;
import org.json.JSONObject;

public final class Payload {
    public interface Source {
        byte[] read(String name) throws IOException;
    }

    public final Map<String, byte[]> files = new LinkedHashMap<>();
    // every name the page library takes from the head unit, with the library that has to offer it
    public final Map<String, String> needs = new LinkedHashMap<>();
    public String version;
    public String built;

    private static byte[] read(Source source, String name) throws UserError {
        try {
            return source.read(name);
        } catch (IOException error) {
            throw new UserError("A file is missing from the app: " + name + ".");
        }
    }

    public static Payload load(Source source) throws UserError {
        Payload payload = new Payload();
        try {
            JSONObject list = new JSONObject(new String(read(source, "payload.json"), StandardCharsets.UTF_8));
            payload.version = list.getString("version");
            payload.built = list.getString("built");
            List<String> names = new ArrayList<>(App.FILES);
            names.add("symbols.txt");
            for (String name : names) {
                byte[] data = read(source, name);
                if (!sha256(data).equals(list.getJSONObject("files").optString(name))) {
                    throw new UserError("The file " + name + " is not the one from the build.");
                }
                payload.files.put(name, data);
            }
        } catch (JSONException error) {
            throw new UserError("The list of the build is damaged.");
        }
        payload.checkLibrary();
        return payload;
    }

    // symbols.txt has a line "library symbol" for every name the page library needs
    private void checkLibrary() throws UserError {
        String text = new String(files.remove("symbols.txt"), StandardCharsets.ISO_8859_1);
        for (String line : text.split("\r?\n")) {
            String[] row = line.trim().split("\\s+");
            if (row.length > 1) needs.put(row[1], row[0]);
        }
        Elf library = Elf.read(files.get(App.LIBRARY));
        if (!library.offers.contains("pluginAppInfo") || !library.needs.equals(needs.keySet())) {
            throw new UserError("The page library does not match its list of symbols.");
        }
    }

    static String sha256(byte[] data) {
        try {
            StringBuilder hex = new StringBuilder();
            for (byte b : MessageDigest.getInstance("SHA-256").digest(data)) hex.append(String.format("%02x", b));
            return hex.toString();
        } catch (NoSuchAlgorithmException error) {
            throw new IllegalStateException(error);
        }
    }
}
