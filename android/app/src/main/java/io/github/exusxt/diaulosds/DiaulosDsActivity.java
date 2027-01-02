package io.github.exusxt.diaulosds;

import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.PowerManager;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.RelativeLayout;
import android.widget.Toast;
import com.teamhippodrome.diaulos.DiaulosActivity;
import io.github.kalasyan.recompa.sdk.RecompaAsset;
import io.github.kalasyan.recompa.sdk.RecompaLaunch;
import io.github.kalasyan.recompa.sdk.RecompaPick;
import io.github.kalasyan.recompa.sdk.RecompaProtocol;
import io.github.kalasyan.recompa.sdk.RecompaSdk;
import java.io.IOException;
import java.io.OutputStream;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.Map;

// Upstream's activity plus the lower screen, which exists only while the game is in front, and what the launcher's
// Diaulos DS page and the Tools tab need from Android (src/port/ds/services.cpp, tools.cpp).
public class DiaulosDsActivity extends DiaulosActivity {
    private static final int SAVE_REPORT = 0x5D16, PICK_RECOMPA = 0x5D17; // (SDL counts its own requests up from 0)
    // The assets in recompa.json; the game's ROM last, so that its language is there when the launcher sees it
    private static final String[] ASSETS = { "language-es", "language-jp", "language-de", "language-fr", "language-it", "rom" };

    private static native void lifecycle(boolean resumed, float refreshHz);
    private static native void recompaState(boolean installed, boolean listed);
    private static native void recompaFile(String asset, String uri, String error, boolean asked);

    private final BattlePanel.Displays displays = new BattlePanel.Displays(this);
    private boolean exporting;
    private byte[] report;
    private String savedMessage, failureMessage;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (state == null) receiveFromRecompa(getIntent());
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        receiveFromRecompa(intent);
    }

    @Override
    protected void onResume() {
        recordDisplay(true);
        super.onResume();
        if (mBrokenLibraries) return;
        recompaState(RecompaSdk.isRecompaInstalled(this), recompaPage() != null);
        displays.start();
    }

    @Override
    protected void onPause() {
        recordDisplay(false);
        displays.stop();
        super.onPause();
    }

    private void recordDisplay(boolean resumed) {
        if (!mBrokenLibraries) lifecycle(resumed, getWindowManager().getDefaultDisplay().getRefreshRate());
    }

    // ---- one screen: the lower screen's pages and the controller around the game (PanelLayout) ----

    private boolean split;

    PanelLayout addPanel() {
        PanelLayout panel = new PanelLayout(this, true);
        mLayout.addView(panel, new RelativeLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        // Android paints a black strip over the lowest buttons while the navigation bar is there, even an empty one.
        // (Without this flag, which the app's old theme does not set, the strip is black whatever its color.)
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_DRAWS_SYSTEM_BAR_BACKGROUNDS);
        getWindow().setNavigationBarColor(Color.TRANSPARENT);
        getWindow().setNavigationBarContrastEnforced(false);
        split = true;
        hideBars();
        return panel;
    }

    private void hideBars() {
        if (!split || Build.VERSION.SDK_INT < 30) return;
        WindowInsetsController bars = getWindow().getInsetsController();
        if (bars == null) return;
        bars.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
        bars.hide(WindowInsets.Type.systemBars());
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideBars();
    }

    // at: left, top, right, bottom. SDL follows the surface's new size by itself.
    void placeGame(int[] at) {
        if (mSurface == null) return;
        RelativeLayout.LayoutParams game = new RelativeLayout.LayoutParams(at[2] - at[0], at[3] - at[1]);
        game.leftMargin = at[0];
        game.topMargin = at[1];
        mSurface.setLayoutParams(game);
    }

    // ---- called from native code ----

    // The Pokédex favorites and its Auto cry switch (Pokedex.java) as "star25,star150,cry", for the backup of everything
    // (launcher_page.inl): with null it only reads, otherwise it stores the given ones first.
    public String dexFavorites(String set) {
        SharedPreferences prefs = getSharedPreferences("ds-dex", MODE_PRIVATE);
        if (set != null) {
            SharedPreferences.Editor edit = prefs.edit().clear();
            for (String key : set.split(",")) {
                if (key.matches("star[0-9]{1,3}|cry")) edit.putBoolean(key, true);
            }
            edit.commit(); // (the app ends right after)
        }
        StringBuilder all = new StringBuilder();
        for (Map.Entry<String, ?> entry : prefs.getAll().entrySet()) {
            if (!Boolean.TRUE.equals(entry.getValue())) continue;
            if (all.length() > 0) all.append(',');
            all.append(entry.getKey());
        }
        return all.toString();
    }

    public void openWorkshopLibrary(String romPath) { runOnUiThread(() -> Workshop.standalone(this, romPath)); }

    public void checkRelease(boolean automatic) { ReleaseCheck.start(getApplicationContext(), automatic); }

    public int thermalStatus() {
        PowerManager power = getSystemService(PowerManager.class);
        return power == null ? -1 : power.getCurrentThermalStatus();
    }

    public void requestRecompa(String asset) {
        runOnUiThread(() -> {
            if (!RecompaSdk.requestAsset(this, asset, PICK_RECOMPA)) recompaFile(asset, null, null, true);
        });
    }

    public void openRecompa() {
        runOnUiThread(() -> {
            String page = recompaPage();
            if (page != null) RecompaSdk.openInRecompa(this, page);
        });
    }

    // ---- the ROMs from the Recompa app; the launcher imports and checks them ----

    // Diaulos DS's id in Recompa's catalog, known once Recompa has opened the app
    private String recompaPage() { return getPreferences(MODE_PRIVATE).getString("recompaPage", null); }

    private static boolean isContent(RecompaAsset asset) {
        return asset != null && "content".equals(asset.getUri().getScheme());
    }

    private void receiveFromRecompa(Intent intent) {
        if (mBrokenLibraries) return;
        try {
            RecompaLaunch launch = RecompaSdk.launch(intent);
            if (launch == null) return;
            String page = launch.getPortId();
            if (page != null && !page.isEmpty()) getPreferences(MODE_PRIVATE).edit().putString("recompaPage", page).apply();
            for (String id : ASSETS) {
                RecompaAsset rom = launch.asset(id);
                if (isContent(rom)) recompaFile(id, rom.getUri().toString(), null, false);
            }
        } catch (RuntimeException e) { // (extras another app made up)
            android.util.Log.w("diaulos", "Recompa launch ignored", e);
        }
    }

    private void recompaPicked(int result, Intent data) {
        RecompaPick pick = RecompaSdk.pickResult(result, data);
        RecompaAsset rom = pick.getAsset();
        if (isContent(rom)) recompaFile(rom.getId(), rom.getUri().toString(), null, true);
        else if (!RecompaProtocol.ERROR_CANCELLED.equals(pick.getError())) recompaFile(null, null, pick.getError(), true);
    }

    // ---- the diagnostics from the Tools tab ----

    // The file picker pauses the activity, which closes the lower screen: the report waits here.
    void exportDiagnostics(String saved, String failed) {
        if (exporting) return;
        exporting = true;
        savedMessage = saved;
        failureMessage = failed;
        PanelTools.WORKER.execute(() -> {
            byte[] data = PanelTools.report();
            runOnUiThread(() -> {
                if (isFinishing() || isDestroyed()) return;
                if (data == null || data.length == 0) {
                    finishExport(false);
                    return;
                }
                report = data;
                String stamp = new SimpleDateFormat("yyyy-MM-dd_HH-mm-ss", Locale.US).format(new Date());
                Intent save = new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
                    .setType("text/plain").putExtra(Intent.EXTRA_TITLE, "Diaulos-DS-Diagnostics_" + stamp + ".txt");
                try {
                    startActivityForResult(save, SAVE_REPORT);
                } catch (ActivityNotFoundException | SecurityException e) {
                    finishExport(false);
                }
            });
        });
    }

    private void finishExport(boolean ok) {
        report = null;
        exporting = false;
        if (!isDestroyed()) Toast.makeText(this, ok ? savedMessage : failureMessage, Toast.LENGTH_SHORT).show();
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        if (request == PICK_RECOMPA) {
            if (!mBrokenLibraries) recompaPicked(result, data);
            return;
        }
        if (request != SAVE_REPORT) {
            super.onActivityResult(request, result, data);
            return;
        }
        if (result != RESULT_OK) { // (cancelled)
            report = null;
            exporting = false;
            return;
        }
        Uri uri = data == null ? null : data.getData();
        byte[] body = report;
        if (uri == null || body == null) {
            finishExport(false);
            return;
        }
        PanelTools.WORKER.execute(() -> {
            boolean ok = false;
            try (OutputStream out = getContentResolver().openOutputStream(uri, "wt")) {
                if (out == null) throw new IOException();
                out.write(body);
                ok = true;
            } catch (IOException | RuntimeException e) {
                android.util.Log.w("diaulos", "Diagnostics not written", e);
            }
            boolean written = ok;
            runOnUiThread(() -> finishExport(written));
        });
    }
}
