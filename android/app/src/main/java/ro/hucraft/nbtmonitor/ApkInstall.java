// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// downloads a newer app straight into android's installer, which asks the person before it installs
package ro.hucraft.nbtmonitor;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.os.Build;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.function.IntConsumer;
import ro.hucraft.nbtmonitor.core.UserError;

final class ApkInstall {
    private static final int WAIT = 15000;

    private ApkInstall() {
    }

    // the car's cable has no internet, so the request goes over a network that does
    static HttpURLConnection open(Context context, String url) throws IOException, UserError {
        ConnectivityManager networks = context.getSystemService(ConnectivityManager.class);
        for (Network network : networks.getAllNetworks()) {
            NetworkCapabilities can = networks.getNetworkCapabilities(network);
            if (can == null || !can.hasCapability(NetworkCapabilities.NET_CAPABILITY_VALIDATED)) continue;
            HttpURLConnection link = (HttpURLConnection) network.openConnection(new URL(url));
            link.setConnectTimeout(WAIT);
            link.setReadTimeout(WAIT);
            link.setRequestProperty("User-Agent", "HUCraft-app");
            int code = link.getResponseCode();
            if (code != 200) throw new UserError("The update server answered HTTP " + code + ".");
            return link;
        }
        throw new UserError("No internet. Turn on Wi-Fi or mobile data and try again.");
    }

    // android itself refuses an app signed with another key, and the session refuses another app
    static void from(Context context, String url, IntConsumer percent) throws IOException, UserError {
        HttpURLConnection link = open(context, url);
        long size = link.getContentLengthLong();
        PackageInstaller installer = context.getPackageManager().getPackageInstaller();
        PackageInstaller.SessionParams wanted =
            new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        wanted.setAppPackageName(context.getPackageName());
        int id = installer.createSession(wanted);
        try (PackageInstaller.Session session = installer.openSession(id)) {
            try (InputStream in = link.getInputStream(); OutputStream out = session.openWrite("app", 0, size)) {
                copy(in, out, size, percent);
                session.fsync(out);
            }
            session.commit(answerTo(context, id).getIntentSender());
        } catch (IOException | RuntimeException error) {
            installer.abandonSession(id);
            throw error;
        }
    }

    private static void copy(InputStream in, OutputStream out, long size, IntConsumer percent) throws IOException {
        byte[] part = new byte[65536];
        long done = 0;
        int shown = -1;
        for (int n = in.read(part); n >= 0; n = in.read(part)) {
            out.write(part, 0, n);
            done += n;
            int now = size > 0 ? (int) (100 * done / size) : 0;
            if (now != shown) percent.accept(shown = now);
        }
        if (size > 0 && done != size) throw new IOException("The download stopped early.");
    }

    private static PendingIntent answerTo(Context context, int id) {
        Intent status = new Intent(context, UpdateStatus.class);
        int flags = PendingIntent.FLAG_UPDATE_CURRENT
            | (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S ? PendingIntent.FLAG_MUTABLE : 0);
        return PendingIntent.getBroadcast(context, id, status, flags);
    }
}
