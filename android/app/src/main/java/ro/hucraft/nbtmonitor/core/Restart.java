// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// restarting the head unit the one safe way: a diagnostic reset through the gateway, never a shell shutdown
package ro.hucraft.nbtmonitor.core;

import java.nio.charset.StandardCharsets;
import java.util.List;

public final class Restart {
    public interface Car {
        List<String> gateways(String localAddress);

        void reset(String gateway, String localAddress) throws UserError;
    }

    public static final Car ENET = new Car() {
        public List<String> gateways(String localAddress) {
            return Gateway.find(localAddress, "169.254.255.255", 6811, 3000);
        }

        public void reset(String gateway, String localAddress) throws UserError {
            Gateway.reset(gateway, localAddress, 6801, 5000);
        }
    };

    private Restart() {
    }

    // a restart that was asked for is not a failed start, also while a new page is still proving itself.
    // true when the mark was taken, so that it can be put back
    static boolean forgiveStart(Unit unit) throws UserError {
        if (unit.exists(App.at("disabled")) || !unit.exists(App.at("attempt"))) return false;
        byte[] log = unit.text(App.PAGE_LOG);
        if (log == null || !new String(log, StandardCharsets.ISO_8859_1).contains("load: attempt recorded")) {
            return false;
        }
        unit.remove(App.at("attempt"));
        return true;
    }

    public static void restart(Unit unit, String localAddress, Car car) throws UserError {
        if (localAddress == null) {
            throw new UserError("The network adapter of the head unit is unknown. Connect again.");
        }
        List<String> gateways = car.gateways(localAddress);
        if (gateways.isEmpty()) {
            throw new UserError("The car gateway was not found. Hold the volume button for 20 seconds.");
        }
        if (gateways.size() > 1) {
            throw new UserError("More than one car answers on the cable, so no restart was sent.");
        }
        boolean taken = forgiveStart(unit);
        try {
            car.reset(gateways.get(0), localAddress);
        } catch (UserError error) {
            if (taken) unit.touch(App.at("attempt"));
            throw error;
        }
    }
}
