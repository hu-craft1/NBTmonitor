// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// a failure with a message meant for the person holding the phone
package ro.hucraft.nbtmonitor.core;

public class UserError extends Exception {
    public UserError(String message) {
        super(message);
    }
}
