// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// asks a pretend gateway for a restart and says how it ended
import java.util.List;
import ro.hucraft.nbtmonitor.core.Gateway;
import ro.hucraft.nbtmonitor.core.UserError;

public class GatewayCheck {
    // arguments: "find" or "reset", then the port
    public static void main(String[] args) {
        int port = Integer.parseInt(args[1]);
        if (args[0].equals("find")) {
            List<String> found = Gateway.find("127.0.0.1", "127.0.0.1", port, 700);
            System.out.println(String.join(",", found));
            return;
        }
        try {
            Gateway.reset("127.0.0.1", "127.0.0.1", port, 700);
            System.out.println("restarted");
        } catch (UserError error) {
            System.out.println(error.getMessage());
        }
    }
}
