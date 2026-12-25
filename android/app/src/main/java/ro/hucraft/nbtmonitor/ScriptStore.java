// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the nbtmonitor this phone would put on the car: a downloaded update, or the one inside the app
package ro.hucraft.nbtmonitor;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.Map;
import ro.hucraft.nbtmonitor.core.Payload;
import ro.hucraft.nbtmonitor.core.Release;
import ro.hucraft.nbtmonitor.core.SignedPackage;
import ro.hucraft.nbtmonitor.core.UserError;

final class ScriptStore {
    private final Context context;
    private final File kept;
    private final Payload.Source packed;

    ScriptStore(Context context) {
        this.context = context;
        this.kept = new File(context.getFilesDir(), "nbtmonitor.jar");
        this.packed = Assets.payload(context.getAssets());
    }

    // the signature is checked again every time the kept file is used
    Payload.Source source() {
        if (kept.exists()) {
            try {
                Payload.Source update = opened(kept);
                if (Release.compare(Payload.load(update).version, Payload.load(packed).version) > 0) return update;
            } catch (UserError unusable) {
                // the files inside the app are always good
            }
        }
        return packed;
    }

    String version() throws UserError {
        return Payload.load(source()).version;
    }

    // keeps a downloaded update only if it is signed like the app, complete and newer
    String download(InputStream from) throws IOException, UserError {
        File arriving = new File(context.getFilesDir(), "nbtmonitor.new");
        try (InputStream in = from) {
            Files.copy(in, arriving.toPath(), StandardCopyOption.REPLACE_EXISTING);
        }
        String version = Payload.load(opened(arriving)).version;
        if (Release.compare(version, version()) <= 0) throw new UserError("This phone already has that version.");
        if (!arriving.renameTo(kept)) throw new UserError("The update could not be saved.");
        return version;
    }

    private Payload.Source opened(File jar) throws UserError {
        Map<String, byte[]> files = SignedPackage.open(jar, certificate());
        return name -> {
            byte[] data = files.get(name);
            if (data == null) throw new FileNotFoundException(name);
            return data;
        };
    }

    // the certificate of the key this app was signed with
    private byte[] certificate() {
        try {
            PackageInfo app = context.getPackageManager()
                .getPackageInfo(context.getPackageName(), PackageManager.GET_SIGNING_CERTIFICATES);
            return app.signingInfo.getApkContentsSigners()[0].toByteArray();
        } catch (PackageManager.NameNotFoundException impossible) {
            throw new IllegalStateException(impossible);
        }
    }
}
