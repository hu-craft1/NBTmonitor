// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// serves the page from the app's own files, with the phone's additions; nothing comes from the network
package ro.hucraft.nbtmonitor;

import android.content.res.AssetManager;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

final class Pages extends WebViewClient {
    private static final String HOST = "nbtmonitor.invalid";
    static final String START = "https://" + HOST + "/installer/ui/index.html";

    private final AssetManager assets;

    Pages(AssetManager assets) {
        this.assets = assets;
    }

    private static String typeOf(String path) {
        if (path.endsWith(".html")) return "text/html";
        if (path.endsWith(".css")) return "text/css";
        if (path.endsWith(".js")) return "text/javascript";
        if (path.endsWith(".json")) return "application/json";
        return path.endsWith(".png") ? "image/png" : "application/octet-stream";
    }

    // the page is the pc installer's own: the phone adds its width, its styles and its link to the app
    private InputStream adapted(InputStream page) throws IOException {
        String html = new String(Assets.all(page), StandardCharsets.UTF_8)
            .replace("<meta charset=\"utf-8\">", "<meta charset=\"utf-8\">"
                + "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">")
            .replace("</head>", "<link rel=\"stylesheet\" href=\"phone/phone.css\"></head>")
            .replace("<script src=\"wizard.js\">",
                "<script src=\"phone/phone.js\"></script><script src=\"wizard.js\">")
            .replace("</body>",
                "<script src=\"phone/hub.js\"></script><script src=\"phone/welcome.js\"></script>"
                    + "<script src=\"phone/update.js\"></script></body>");
        return new ByteArrayInputStream(html.getBytes(StandardCharsets.UTF_8));
    }

    @Override
    public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
        String path = request.getUrl().getPath();
        if (HOST.equals(request.getUrl().getHost()) && path != null && path.length() > 1) {
            String name = path.substring(1);
            // the phone's own files lie beside the assets of the installer's page
            if (name.startsWith("installer/ui/phone/")) name = name.substring("installer/ui/".length());
            try {
                InputStream data = assets.open(name);
                if (name.endsWith("index.html")) data = adapted(data);
                return new WebResourceResponse(typeOf(name), "utf-8", data);
            } catch (IOException missing) {
                // answered below as not found
            }
        }
        return new WebResourceResponse("text/plain", "utf-8", 404, "Not found", null,
            new ByteArrayInputStream(new byte[0]));
    }

    // the window shows only its own page
    @Override
    public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
        return true;
    }
}
