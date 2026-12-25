// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// where android's installer reports; closed to other apps in the manifest
package ro.hucraft.nbtmonitor;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import java.util.function.Consumer;

public class UpdateStatus extends BroadcastReceiver {
    // set while the app's screen is there to say what went wrong
    static volatile Consumer<String> failed;

    // android reports here: first that the person has to agree, later only a failure
    @Override
    @SuppressWarnings("deprecation")
    public void onReceive(Context context, Intent intent) {
        int status = intent.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
        if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
            Intent question = intent.getParcelableExtra(Intent.EXTRA_INTENT);
            if (question != null) context.startActivity(question.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        } else if (status != PackageInstaller.STATUS_SUCCESS && failed != null) {
            failed.accept("Not installed: " + intent.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE));
        }
    }
}
