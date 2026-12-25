// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what the page may ask of the app; one request at a time, away from the screen's thread
package ro.hucraft.nbtmonitor;

import android.app.Activity;
import android.app.DownloadManager;
import android.content.Intent;
import android.provider.Settings;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import org.json.JSONException;
import org.json.JSONObject;
import ro.hucraft.nbtmonitor.core.Jobs;
import ro.hucraft.nbtmonitor.core.Payload;
import ro.hucraft.nbtmonitor.core.Restart;
import ro.hucraft.nbtmonitor.core.Session;
import ro.hucraft.nbtmonitor.core.UserError;

final class Bridge implements Jobs.Host {
    private final Activity activity;
    private final WebView page;
    private final CarLink link;
    private final ScriptStore scripts;
    private final Jobs jobs = new Jobs(this, Restart.ENET);
    private final ExecutorService work = Executors.newSingleThreadExecutor();
    private final ScheduledExecutorService watch = Executors.newSingleThreadScheduledExecutor();
    private final AtomicBoolean busy = new AtomicBoolean();

    Bridge(Activity activity, WebView page) {
        this.activity = activity;
        this.page = page;
        this.link = new CarLink(activity);
        this.scripts = new ScriptStore(activity);
        watch.scheduleWithFixedDelay(this::noticeLoss, 2, 2, TimeUnit.SECONDS);
    }

    boolean busy() {
        return busy.get();
    }

    ScriptStore scripts() {
        return scripts;
    }

    // one thing at a time, an update included
    AtomicBoolean busyFlag() {
        return busy;
    }

    void close() {
        watch.shutdownNow();
        work.execute(jobs::drop);
        work.shutdown();
    }

    private void noticeLoss() {
        Session session = jobs.session();
        if (session == null || session.alive() || busy.get()) return;
        jobs.drop();
        link.release();
        tell("window.nbtmonitorEvent('lost', null)");
    }

    private void tell(String script) {
        page.post(() -> page.evaluateJavascript(script, null));
    }

    @JavascriptInterface
    public void ask(int id, String name, String input) {
        if (!busy.compareAndSet(false, true)) {
            tell("window.nbtmonitorReply(" + id + ", {error: 'Still working on the previous operation.'})");
            return;
        }
        work.execute(() -> {
            JSONObject answer;
            try {
                if (name.equals("connect") || name.equals("search")) link.bind();
                answer = jobs.answer(name, new JSONObject(input));
            } catch (JSONException impossible) {
                throw new IllegalStateException(impossible);
            } finally {
                busy.set(false);
            }
            // without a session the phone's other traffic goes its usual way again
            if (jobs.session() == null) link.release();
            tell("window.nbtmonitorReply(" + id + ", " + answer + ")");
        });
    }

    // the phone's address on the car's network, or nothing
    @JavascriptInterface
    public String carAddress() {
        String address = link.address();
        return address == null ? "" : address;
    }

    @JavascriptInterface
    public void openSettings() {
        activity.startActivity(new Intent(Settings.ACTION_WIRELESS_SETTINGS));
    }

    @JavascriptInterface
    public void showDownloads() {
        activity.startActivity(new Intent(DownloadManager.ACTION_VIEW_DOWNLOADS));
    }

    @Override
    public Payload.Source payload() {
        return scripts.source();
    }

    @Override
    public void event(String name, JSONObject data) {
        tell("window.nbtmonitorEvent('" + name + "', " + data + ")");
    }

    @Override
    public String saveLogs(Map<String, byte[]> logs) throws UserError {
        return Downloads.save(activity, logs);
    }
}
