// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// opens a script update as the phone does and says how it ended
import java.io.File;
import java.io.FileNotFoundException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Map;
import ro.hucraft.nbtmonitor.core.Payload;
import ro.hucraft.nbtmonitor.core.SignedPackage;
import ro.hucraft.nbtmonitor.core.UserError;

public class SignedCheck {
    // arguments: the update, then the certificate the app was signed with
    public static void main(String[] args) throws Exception {
        try {
            Map<String, byte[]> files = SignedPackage.open(new File(args[0]), Files.readAllBytes(Path.of(args[1])));
            Payload payload = Payload.load(name -> {
                byte[] data = files.get(name);
                if (data == null) throw new FileNotFoundException(name);
                return data;
            });
            System.out.println("ok " + payload.version);
        } catch (UserError error) {
            System.out.println(error.getMessage());
        }
    }
}
