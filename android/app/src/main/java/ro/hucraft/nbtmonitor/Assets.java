// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// reads the files packed in the app
package ro.hucraft.nbtmonitor;

import android.content.res.AssetManager;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import ro.hucraft.nbtmonitor.core.Payload;

final class Assets {
    private Assets() {
    }

    static byte[] all(InputStream in) throws IOException {
        try (InputStream open = in) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] part = new byte[65536];
            for (int n = open.read(part); n >= 0; n = open.read(part)) out.write(part, 0, n);
            return out.toByteArray();
        }
    }

    // the files that go on the head unit
    static Payload.Source payload(AssetManager assets) {
        return name -> all(assets.open("payload/" + name));
    }
}
