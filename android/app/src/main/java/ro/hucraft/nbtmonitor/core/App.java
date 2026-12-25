// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what NBTmonitor puts on the head unit, and where: the same as installer/core/app.js
package ro.hucraft.nbtmonitor.core;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

public final class App {
    public static final String FOLDER = "/var/opt/hmi/data/rw/Plugins/Dpf";
    public static final String LIBRARY = "libDpf.so";
    public static final String MANIFEST = "Dpf.manifest";
    // the manifest comes last: without it iDrive does not load the folder
    public static final List<String> FILES = Arrays.asList(LIBRARY, "Dpf.xml", "Dpf_ALL_Texts.zip",
        "Dpf_ALL_Images.zip", "nbt_sport", "nbt_dpf", "dids.cfg", MANIFEST);
    public static final List<String> PROGRAMS = Arrays.asList(LIBRARY, "nbt_sport", "nbt_dpf");
    // marks written by the startup guard of the page
    public static final List<String> FLAGS =
        Arrays.asList("armed", "attempt", "disabled", "proven", "displayed", "active");
    // what the page keeps itself: the choice of OPTION > Settings
    public static final List<String> SETTINGS = Arrays.asList("cylinders");
    public static final String PAGE_LOG = "/fs/ram3/dpf-page.log";
    public static final List<String> LOGS = Arrays.asList(PAGE_LOG, "/fs/ram3/dpf-reader.log");
    public static final List<String> FRAMEWORK = Arrays.asList("libAppFramework.A.so", "libCoreFramework.A.so");
    public static final String FRAMEWORK_FOLDER = "/opt/hmi/lib/";
    // a removal that was asked for is finished once a restart has cleared the second mark
    public static final String REMOVAL_ASKED = "/var/opt/hmi/data/rw/.nbtmonitor-remove";
    public static final String REMOVAL_WAITS = "/fs/ram3/.nbtmonitor-remove";

    private App() {
    }

    public static String at(String name) {
        return FOLDER + "/" + name;
    }

    public static List<String> everyFile() {
        List<String> names = new ArrayList<>();
        for (List<String> group : Arrays.asList(FILES, FLAGS, SETTINGS)) {
            for (String name : group) {
                names.add(name);
                names.add(name + ".tmp");
            }
        }
        return names;
    }
}
