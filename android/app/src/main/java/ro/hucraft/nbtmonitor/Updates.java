// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what the page may ask about newer versions: of the app and of nbtmonitor
package ro.hucraft.nbtmonitor;

import android.app.Activity;
import android.content.pm.PackageManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;
import org.json.JSONException;
import org.json.JSONObject;
import ro.hucraft.nbtmonitor.core.Release;
import ro.hucraft.nbtmonitor.core.UserError;

final class Updates {
    // newer versions are looked for in the releases of this repository, which has to be public
    private static final String RELEASES = "https://api.github.com/repos/hu-craft1/NBTmonitor/releases?per_page=100";

    private interface Task {
        void run() throws Exception;
    }

    private final Activity activity;
    private final WebView page;
    private final AtomicBoolean busy;
    private final ExecutorService work = Executors.newSingleThreadExecutor();
    private final ScriptStore scripts;
    private volatile Release app;
    private volatile Release script;

    Updates(Activity activity, WebView page, AtomicBoolean busy, ScriptStore scripts) {
        this.activity = activity;
        this.page = page;
        this.busy = busy;
        this.scripts = scripts;
        UpdateStatus.failed = this::fail;
    }

    void close() {
        UpdateStatus.failed = null;
        work.shutdown();
    }

    @JavascriptInterface
    public String version() {
        try {
            return activity.getPackageManager().getPackageInfo(activity.getPackageName(), 0).versionName;
        } catch (PackageManager.NameNotFoundException impossible) {
            throw new IllegalStateException(impossible);
        }
    }

    @JavascriptInterface
    public String scriptVersion() {
        try {
            return scripts.version();
        } catch (UserError damaged) {
            return "?";
        }
    }

    @JavascriptInterface
    public void check() {
        run(() -> {
            byte[] answer = Assets.all(ApkInstall.open(activity, RELEASES).getInputStream());
            String releases = new String(answer, StandardCharsets.UTF_8);
            app = Release.newer(releases, Release.APP, version());
            script = Release.newer(releases, Release.SCRIPT, scripts.version());
            JSONObject news = news(app == null && script == null ? "latest" : "available");
            if (app != null) news.put("app", app.version);
            if (script != null) news.put("script", script.version);
            tell(news);
        });
    }

    // nbtmonitor first: the app's own update ends with the app starting again
    @JavascriptInterface
    public void install() {
        run(() -> {
            if (script != null) {
                String version = scripts.download(ApkInstall.open(activity, script.url).getInputStream());
                script = null;
                tell(news("script").put("version", version).put("more", app != null));
            }
            if (app != null) {
                ApkInstall.from(activity, app.url, this::progress);
                tell(news("confirm"));
            }
        });
    }

    private void run(Task task) {
        if (!busy.compareAndSet(false, true)) {
            fail("Still working on the previous operation.");
            return;
        }
        work.execute(() -> {
            try {
                task.run();
            } catch (UserError error) {
                fail(error.getMessage());
            } catch (Exception error) {
                fail("The update failed: " + error.getMessage());
            } finally {
                busy.set(false);
            }
        });
    }

    private static JSONObject news(String state) throws JSONException {
        return new JSONObject().put("state", state);
    }

    private void progress(int percent) {
        try {
            tell(news("downloading").put("percent", percent));
        } catch (JSONException impossible) {
            throw new IllegalStateException(impossible);
        }
    }

    private void fail(String text) {
        try {
            tell(news("error").put("text", text));
        } catch (JSONException impossible) {
            throw new IllegalStateException(impossible);
        }
    }

    private void tell(JSONObject news) {
        page.post(() -> page.evaluateJavascript("window.hucraftUpdate(" + news + ")", null));
    }
}
