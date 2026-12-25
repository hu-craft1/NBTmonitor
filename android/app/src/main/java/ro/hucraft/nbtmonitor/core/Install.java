// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// installing and removing NBTmonitor, in an order that leaves a cut connection harmless
package ro.hucraft.nbtmonitor.core;

import java.nio.charset.StandardCharsets;
import java.util.HashSet;
import java.util.Map;
import java.util.Set;

public final class Install {
    public interface Report {
        void step(String text, int done, int total);
    }

    private Install() {
    }

    // every name the page library takes from iDrive has to be in this head unit's libraries
    private static void checkFramework(Unit unit, Map<String, String> needs) throws UserError {
        Set<String> offered = new HashSet<>();
        for (String name : App.FRAMEWORK) {
            offered.addAll(Elf.read(unit.fetch(App.FRAMEWORK_FOLDER + name)).offers);
        }
        int missing = 0;
        for (Map.Entry<String, String> need : needs.entrySet()) {
            if (App.FRAMEWORK.contains(need.getValue()) && !offered.contains(need.getKey())) missing++;
        }
        if (missing > 0) {
            throw new UserError("The iDrive version on the head unit does not match (missing functions: " + missing
                + "). Nothing was copied.");
        }
    }

    public static void install(Unit unit, Payload payload, Report report) throws UserError {
        int steps = App.FILES.size() + 3;
        report.step("Checking the iDrive version", 0, steps);
        checkFramework(unit, payload.needs);
        if (!Folder.present(unit)) unit.run("mkdir -p '" + App.FOLDER + "'");
        Folder.regularFiles(unit);
        // without these two iDrive leaves the folder alone, so a copy cut short is never loaded
        unit.remove(App.at("armed"));
        unit.remove(App.at(App.MANIFEST));
        unit.run("chmod 0755 '" + App.FOLDER + "'");
        int index = 0;
        for (String name : App.FILES) {
            report.step("Copying " + name, ++index, steps);
            unit.write(App.at(name), payload.files.get(name), App.PROGRAMS.contains(name) ? "0755" : "0644");
        }
        report.step("Activating", App.FILES.size() + 1, steps);
        // a new library proves itself again from the next start
        for (String name : new String[] {"proven", "displayed", "active", "disabled", "attempt"}) {
            unit.remove(App.at(name));
            unit.remove(App.at(name + ".tmp"));
        }
        unit.write(App.at("armed"), "1\n".getBytes(StandardCharsets.US_ASCII), "0644");
        unit.remove(App.REMOVAL_ASKED);
        unit.remove(App.REMOVAL_WAITS);
        report.step("Done", steps, steps);
    }

    // the library may be loaded now: it is switched off here and deleted after a restart
    public static String askRemoval(Unit unit) throws UserError {
        if (!Folder.present(unit)) return "none";
        Folder.regularFiles(unit);
        unit.touch(App.REMOVAL_WAITS);
        unit.touch(App.REMOVAL_ASKED);
        unit.remove(App.at("armed"));
        unit.remove(App.at(App.MANIFEST));
        return "restart";
    }

    // called after a connection is made: null, "restart" while it still waits, or "removed"
    public static String finishRemoval(Unit unit) throws UserError {
        if (!unit.exists(App.REMOVAL_ASKED)) return null;
        boolean installedAgain = unit.exists(App.at(App.MANIFEST));
        if (!installedAgain && unit.exists(App.REMOVAL_WAITS)) return "restart";
        if (!installedAgain) Folder.empty(unit);
        unit.remove(App.REMOVAL_ASKED);
        unit.remove(App.REMOVAL_WAITS);
        return installedAgain ? null : "removed";
    }
}
