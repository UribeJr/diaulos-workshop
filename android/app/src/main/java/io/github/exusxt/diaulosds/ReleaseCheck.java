package io.github.exusxt.diaulosds;

import android.content.Context;
import android.content.SharedPreferences;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.URL;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONObject;

// Asks GitHub for our latest stable release. No account, ROM data or file paths are sent.
final class ReleaseCheck {
    private static final String API = "https://api.github.com/repos/UribeJr/diaulos-workshop/releases/latest";
    private static final long DAY = 86400000L;
    private static final int LIMIT = 524288;

    // "v…" the newer release's tag, "=" none, "-" no answer, "" the automatic check already ran today
    private static native void completed(String result);

    static boolean newer(String tag, String installed) {
        String base = installed.split("[+]", 2)[0], version = "[0-9]{1,8}([.][0-9]{1,8}){2}";
        if (!tag.matches("v" + version) || !base.matches(version)) throw new IllegalArgumentException(tag);
        String[] a = tag.substring(1).split("[.]"), b = base.split("[.]");
        for (int i = 0; i < 3; i++) {
            int difference = Integer.parseInt(a[i]) - Integer.parseInt(b[i]);
            if (difference != 0) return difference > 0;
        }
        return false;
    }

    // null while there is no release at all
    private static String latest() throws Exception {
        HttpsURLConnection c = (HttpsURLConnection) new URL(API).openConnection();
        c.setConnectTimeout(6000);
        c.setReadTimeout(8000);
        c.setRequestProperty("User-Agent", "Diaulos-Workshop-Android");
        c.setRequestProperty("Accept", "application/vnd.github+json");
        c.setUseCaches(false);
        c.setInstanceFollowRedirects(false);
        try {
            if (c.getResponseCode() == 404) return null;
            if (c.getResponseCode() != 200) throw new IOException();
            try (InputStream in = c.getInputStream(); ByteArrayOutputStream out = new ByteArrayOutputStream()) {
                byte[] buffer = new byte[4096];
                for (int n; (n = in.read(buffer)) != -1;) {
                    if (out.size() + n > LIMIT) throw new IOException();
                    out.write(buffer, 0, n);
                }
                JSONObject release = new JSONObject(out.toString("UTF-8"));
                if (release.getBoolean("draft") || release.getBoolean("prerelease")) throw new IOException();
                return release.getString("tag_name");
            }
        } finally {
            c.disconnect();
        }
    }

    static void start(Context context, boolean automatic) {
        new Thread(() -> {
            String result = "";
            try {
                SharedPreferences prefs = context.getSharedPreferences("ds-updates", Context.MODE_PRIVATE);
                long now = System.currentTimeMillis(), age = now - prefs.getLong("last", 0);
                if (!automatic || age < 0 || age >= DAY) {
                    String installed = context.getPackageManager().getPackageInfo(context.getPackageName(), 0).versionName;
                    String tag = latest();
                    result = tag != null && newer(tag, installed) ? tag : "=";
                    prefs.edit().putLong("last", now).apply();
                }
            } catch (Exception e) {
                result = "-";
            }
            completed(result);
        }, "ds-release-check").start();
    }

    private ReleaseCheck() {}
}
