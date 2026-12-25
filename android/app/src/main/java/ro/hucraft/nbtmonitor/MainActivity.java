// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the one screen of the app: the same page as the pc installer, on the phone
package ro.hucraft.nbtmonitor;

import android.app.Activity;
import android.graphics.Insets;
import android.os.Bundle;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.widget.FrameLayout;

public class MainActivity extends Activity {
    private Bridge bridge;
    private WebView page;
    private Updates updates;

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        page = new WebView(this);
        WebSettings settings = page.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        page.setWebViewClient(new Pages(getAssets()));
        bridge = new Bridge(this, page);
        page.addJavascriptInterface(bridge, "phone");
        updates = new Updates(this, page, bridge.busyFlag(), bridge.scripts());
        page.addJavascriptInterface(updates, "updates");
        FrameLayout frame = new FrameLayout(this);
        frame.addView(page);
        keepClearOfBars(frame);
        setContentView(frame);
        // the copy to the head unit must not be stopped by a screen that goes dark
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        page.loadUrl(Pages.START);
    }

    private void keepClearOfBars(View frame) {
        frame.setOnApplyWindowInsetsListener((view, insets) -> {
            Insets bars = insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout()
                | WindowInsets.Type.ime());
            view.setPadding(bars.left, bars.top, bars.right, bars.bottom);
            return WindowInsets.CONSUMED;
        });
    }

    @Override
    @SuppressWarnings("deprecation")
    public void onBackPressed() {
        if (bridge.busy()) {
            moveTaskToBack(true);
            return;
        }
        // the page goes back to the list of scripts by itself; from the list, back closes the app
        page.evaluateJavascript("window.hucraftBack && window.hucraftBack()", handled -> {
            if (!"true".equals(handled)) finish();
        });
    }

    @Override
    protected void onDestroy() {
        updates.close();
        if (isFinishing() && !bridge.busy()) bridge.close();
        super.onDestroy();
    }
}
