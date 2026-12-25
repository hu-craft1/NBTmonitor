// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// puts the head unit's logs where the person finds them: the phone's Download folder
package ro.hucraft.nbtmonitor;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.net.Uri;
import android.os.Environment;
import android.provider.MediaStore;
import java.io.IOException;
import java.io.OutputStream;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.Map;
import ro.hucraft.nbtmonitor.core.UserError;

final class Downloads {
    private Downloads() {
    }

    static String save(Context context, Map<String, byte[]> logs) throws UserError {
        String stamp = new SimpleDateFormat("yyyy-MM-dd-HH-mm", Locale.ROOT).format(new Date());
        String folder = Environment.DIRECTORY_DOWNLOADS + "/NBTmonitor-logs-" + stamp;
        ContentResolver resolver = context.getContentResolver();
        for (Map.Entry<String, byte[]> log : logs.entrySet()) {
            ContentValues values = new ContentValues();
            values.put(MediaStore.Downloads.DISPLAY_NAME, log.getKey());
            values.put(MediaStore.Downloads.MIME_TYPE, "text/plain");
            values.put(MediaStore.Downloads.RELATIVE_PATH, folder);
            Uri file = resolver.insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, values);
            if (file == null) throw new UserError("The logs could not be saved on the phone.");
            try (OutputStream out = resolver.openOutputStream(file)) {
                if (out == null) throw new UserError("The logs could not be saved on the phone.");
                out.write(log.getValue());
            } catch (IOException error) {
                throw new UserError("The logs could not be saved: " + error.getMessage());
            }
        }
        return folder;
    }
}
