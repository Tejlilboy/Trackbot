package com.tej.pip;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceError;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import java.net.HttpURLConnection;
import java.net.URL;
import java.util.ArrayList;
import java.util.List;

/**
 * Pip controller: a full-screen, landscape-only wrapper around the page Pip serves.
 * It finds Pip by trying the last address that worked, then pip.local (home WiFi), then
 * 192.168.4.1 (Pip's own hotspot). If none answer, it shows a "can't find Pip" screen with Retry.
 */
public class MainActivity extends Activity {
    private static final String[] DEFAULTS = {"http://pip.local", "http://192.168.4.1"};
    private static final int PICK_FILE = 7;

    private WebView web;
    private SharedPreferences prefs;
    private ValueCallback<Uri[]> fileCallback;
    private volatile boolean searching = false;

    @SuppressLint("SetJavaScriptEnabled")
    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);   // no dimming mid-drive
        prefs = getSharedPreferences("pip", MODE_PRIVATE);

        web = new WebView(this);
        web.setBackgroundColor(0xFF15130F);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setCacheMode(WebSettings.LOAD_NO_CACHE);        // always get the page that matches Pip's firmware
        s.setSupportZoom(false);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER);
        web.addJavascriptInterface(new Bridge(), "PipApp");

        web.setWebViewClient(new WebViewClient() {
            @Override
            public void onReceivedError(WebView v, WebResourceRequest req, WebResourceError err) {
                if (req.isForMainFrame()) findPip();          // lost Pip (or wrong address): search again
            }
        });
        web.setWebChromeClient(new WebChromeClient() {
            @Override   // music tab: let <input type=file> open the phone's file picker
            public boolean onShowFileChooser(WebView v, ValueCallback<Uri[]> cb, FileChooserParams p) {
                if (fileCallback != null) fileCallback.onReceiveValue(null);
                fileCallback = cb;
                Intent i = new Intent(Intent.ACTION_GET_CONTENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("audio/*");
                try { startActivityForResult(Intent.createChooser(i, "Pick a song for Pip"), PICK_FILE); }
                catch (Exception e) { fileCallback = null; return false; }
                return true;
            }
        });

        setContentView(web);
        hideBars();
        findPip();
    }

    /** Try each address in the background; load the first one that answers. */
    private void findPip() {
        if (searching) return;
        searching = true;
        showStatus("Looking for Pip…", false);
        new Thread(() -> {
            List<String> tries = new ArrayList<>();
            String last = prefs.getString("last", null);
            if (last != null) tries.add(last);
            for (String d : DEFAULTS) if (!tries.contains(d)) tries.add(d);
            String found = null;
            for (String a : tries) if (answers(a)) { found = a; break; }
            final String hit = found;
            runOnUiThread(() -> {
                searching = false;
                if (hit != null) { prefs.edit().putString("last", hit).apply(); web.loadUrl(hit + "/"); }
                else showStatus("Can't find Pip", true);
            });
        }).start();
    }

    private static boolean answers(String base) {
        try {
            HttpURLConnection c = (HttpURLConnection) new URL(base + "/").openConnection();
            c.setConnectTimeout(2500);
            c.setReadTimeout(2500);
            c.setRequestMethod("HEAD");
            int code = c.getResponseCode();
            c.disconnect();
            return code > 0 && code < 500;
        } catch (Exception e) {
            return false;
        }
    }

    private void showStatus(String title, boolean failed) {
        String help = failed
                ? "Turn Pip on, then either join his WiFi <b>Pip</b> (password <b>pip12345</b>) or put this phone on the same WiFi as him."
                : "pip.local · 192.168.4.1";
        String btn = failed
                ? "<button onclick='PipApp.retry()'>Retry</button>"
                  + "<div class='man'><input id='a' placeholder='or type his IP, e.g. 192.168.1.42' inputmode='decimal'>"
                  + "<button onclick='PipApp.useAddress(document.getElementById(\"a\").value)'>Connect</button></div>"
                : "<div class='spin'></div>";
        String html = "<html><head><meta name='viewport' content='width=device-width,initial-scale=1'><style>"
                + "body{margin:0;height:100vh;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:16px;"
                + "background:#15130f;color:#8c8270;font:15px Georgia,serif;text-align:center;padding:0 12vw}"
                + "b{color:#ece2cb}h1{color:#ece2cb;font-weight:normal;letter-spacing:4px;font-size:20px;margin:0}"
                + ".eyes{display:flex;gap:14px}.eyes i{width:34px;height:52px;border-radius:12px;background:#ece2cb;animation:bl 3s infinite}"
                + "@keyframes bl{0%,92%,100%{transform:scaleY(1)}96%{transform:scaleY(.1)}}"
                + "button{font:inherit;color:#15130f;background:#ece2cb;border:0;border-radius:14px;padding:12px 34px;font-size:16px}"
                + ".spin{width:22px;height:22px;border:3px solid #38322a;border-top-color:#f0b84a;border-radius:50%;animation:sp 1s linear infinite}"
                + "@keyframes sp{to{transform:rotate(360deg)}}"
                + ".man{display:flex;gap:8px}.man input{font:inherit;background:#1d1a16;color:#ece2cb;border:1px solid #38322a;border-radius:12px;padding:10px;width:240px}"
                + ".man button{padding:10px 16px;background:#1d1a16;color:#ece2cb;border:1px solid #38322a}</style></head><body>"
                + "<div class='eyes'><i></i><i></i></div><h1>" + title + "</h1><div>" + help + "</div>" + btn + "</body></html>";
        web.loadDataWithBaseURL(null, html, "text/html", "utf-8", null);
    }

    private class Bridge {
        @JavascriptInterface public void retry() { runOnUiThread(MainActivity.this::findPip); }
        @JavascriptInterface public void useAddress(String a) {      // the IP Pip prints in the Serial Monitor
            if (a == null || a.trim().isEmpty()) return;
            String base = a.trim();
            if (!base.startsWith("http")) base = "http://" + base;
            if (base.endsWith("/")) base = base.substring(0, base.length() - 1);
            prefs.edit().putString("last", base).apply();
            runOnUiThread(MainActivity.this::findPip);
        }
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        if (req == PICK_FILE && fileCallback != null) {
            Uri[] r = (res == RESULT_OK && data != null && data.getData() != null) ? new Uri[]{data.getData()} : null;
            fileCallback.onReceiveValue(r);
            fileCallback = null;
            return;
        }
        super.onActivityResult(req, res, data);
    }

    /** Immersive full screen: status and navigation bars stay hidden until you swipe from the edge. */
    private void hideBars() {
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController c = getWindow().getInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideBars();
    }

    @Override protected void onResume() { super.onResume(); web.onResume(); }
    @Override protected void onPause() { web.onPause(); super.onPause(); }

    @Override
    @SuppressWarnings("deprecation")
    public void onBackPressed() {
        finish();   // the page has no history worth going back through
    }

    @Override
    protected void onDestroy() {
        web.destroy();
        super.onDestroy();
    }
}
