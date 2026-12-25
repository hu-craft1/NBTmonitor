// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// picks the newest HUCraft app among a repository's releases
package ro.hucraft.nbtmonitor.core;

import java.util.regex.Matcher;
import java.util.regex.Pattern;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

public final class Release {
    public static final Pattern APP = Pattern.compile("HUCraft-(\\d{1,4}\\.\\d{1,4}\\.\\d{1,4})(-release)?\\.apk");
    public static final Pattern SCRIPT = Pattern.compile("NBTmonitor-(\\d{1,4}\\.\\d{1,4}\\.\\d{1,4})\\.jar");

    public final String version;
    public final String url;

    private Release(String version, String url) {
        this.version = version;
        this.url = url;
    }

    // the newest published file of one kind that is newer than the installed version, or nothing
    public static Release newer(String json, Pattern kind, String installed) throws JSONException {
        JSONArray releases = new JSONArray(json);
        Release best = null;
        for (int i = 0; i < releases.length(); i++) {
            JSONObject release = releases.getJSONObject(i);
            if (release.optBoolean("draft") || release.optBoolean("prerelease")) continue;
            JSONArray assets = release.optJSONArray("assets");
            for (int j = 0; assets != null && j < assets.length(); j++) {
                JSONObject asset = assets.getJSONObject(j);
                Matcher name = kind.matcher(asset.optString("name"));
                String url = asset.optString("browser_download_url");
                if (!name.matches() || !url.startsWith("https://github.com/")) continue;
                String version = name.group(1);
                if (compare(version, best == null ? installed : best.version) > 0) best = new Release(version, url);
            }
        }
        return best;
    }

    public static int compare(String one, String other) {
        String[] a = one.split("\\.");
        String[] b = other.split("\\.");
        for (int i = 0; i < 3; i++) {
            int difference = Integer.compare(number(a, i), number(b, i));
            if (difference != 0) return difference;
        }
        return 0;
    }

    private static int number(String[] parts, int i) {
        return i < parts.length && parts[i].matches("\\d{1,4}") ? Integer.parseInt(parts[i]) : 0;
    }
}
