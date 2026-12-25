// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the app's folder on the head unit: whether it is there, what may be in it and how it is emptied
package ro.hucraft.nbtmonitor.core;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

final class Folder {
    private Folder() {
    }

    static boolean present(Unit unit) throws UserError {
        if (unit.is("-L", App.FOLDER)) throw new UserError("The app folder is a link. Nothing was touched.");
        if (!unit.exists(App.FOLDER)) return false;
        if (!unit.is("-d", App.FOLDER)) throw new UserError("There is a file where the app folder should be.");
        return true;
    }

    // writing through a link would change a file somewhere else
    static void regularFiles(Unit unit) throws UserError {
        for (String name : App.everyFile()) {
            String path = App.at(name);
            if (unit.is("-L", path) || (unit.exists(path) && !unit.is("-f", path))) {
                throw new UserError("Something unusual is on the head unit: " + path + ". Nothing was touched.");
            }
        }
    }

    static void empty(Unit unit) throws UserError {
        if (!present(unit)) return;
        regularFiles(unit);
        unit.remove(App.at("armed"));
        unit.remove(App.at(App.MANIFEST));
        for (String name : App.everyFile()) {
            if (!name.equals("armed") && !name.equals(App.MANIFEST)) unit.remove(App.at(name));
        }
        String listing = new String(unit.run("ls -a '" + App.FOLDER + "'"), StandardCharsets.ISO_8859_1);
        List<String> others = new ArrayList<>();
        for (String name : listing.split("\r?\n")) {
            if (!name.isEmpty() && !name.equals(".") && !name.equals("..")) others.add(name);
        }
        if (!others.isEmpty()) {
            throw new UserError("The folder still holds unknown files: " + String.join(", ", others));
        }
        unit.run("rm -r '" + App.FOLDER + "'");
    }
}
