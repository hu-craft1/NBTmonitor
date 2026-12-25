// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what is on the head unit now, and its logs
package ro.hucraft.nbtmonitor.core;

import java.util.LinkedHashMap;
import java.util.Map;

public final class Status {
    public String state;
    // whether the head unit has exactly the files of this build, or null when that cannot be said
    public Boolean current;
    public final Map<String, Boolean> flags = new LinkedHashMap<>();

    private Status() {
    }

    static String describe(boolean there, boolean manifest, boolean library, Map<String, Boolean> flags,
            boolean removing) {
        if (removing && !manifest) return "removing";
        if (!there || (!manifest && !library)) return "none";
        if (!manifest || !library || !flags.get("armed")) return flags.get("disabled") ? "blocked" : "incomplete";
        if (flags.get("disabled")) return "blocked";
        if (flags.get("proven")) return "working";
        return flags.get("attempt") ? "trial" : "waiting";
    }

    public static Status of(Unit unit, Payload payload) throws UserError {
        Status status = new Status();
        boolean removing = unit.exists(App.REMOVAL_ASKED);
        boolean there = Folder.present(unit);
        for (String name : App.FLAGS) status.flags.put(name, there && unit.exists(App.at(name)));
        boolean manifest = there && unit.is("-f", App.at(App.MANIFEST));
        boolean library = there && unit.is("-f", App.at(App.LIBRARY));
        if (manifest && payload != null) {
            boolean current = true;
            for (String name : App.FILES) current = current && unit.holds(App.at(name), payload.files.get(name));
            status.current = current;
        }
        status.state = describe(there, manifest, library, status.flags, removing);
        return status;
    }

    // the logs that are there, by file name
    public static Map<String, byte[]> logs(Unit unit) throws UserError {
        Map<String, byte[]> logs = new LinkedHashMap<>();
        for (String path : App.LOGS) {
            byte[] data = unit.text(path);
            if (data != null) logs.put(path.substring(path.lastIndexOf('/') + 1), data);
        }
        if (logs.isEmpty()) {
            throw new UserError("The head unit has no logs yet. Open NBTmonitor in the car and try again.");
        }
        return logs;
    }
}
