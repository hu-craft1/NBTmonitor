// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// says which file a list of releases offers to a phone that has the given version
import java.nio.charset.StandardCharsets;
import org.json.JSONException;
import ro.hucraft.nbtmonitor.core.Release;

public class ReleaseCheck {
    // arguments: the installed version, "app" or "script"; the releases come on standard input
    public static void main(String[] args) throws Exception {
        String json = new String(System.in.readAllBytes(), StandardCharsets.UTF_8);
        try {
            Release found = Release.newer(json, args[1].equals("app") ? Release.APP : Release.SCRIPT, args[0]);
            System.out.println(found == null ? "none" : found.version + " " + found.url);
        } catch (JSONException error) {
            System.out.println("not a list");
        }
    }
}
