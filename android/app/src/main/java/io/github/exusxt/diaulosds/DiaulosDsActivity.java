package io.github.exusxt.diaulosds;

import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.os.PowerManager;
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

// Upstream's activity plus the lower screen, which exists only while the game is in front, and what the launcher's
// Diaulos DS page and the Tools tab need from Android (src/port/ds/services.cpp, tools.cpp).
public class DiaulosDsActivity extends DiaulosActivity {
    private static final int SAVE_REPORT = 0x5D16, PICK_RECOMPA = 0x5D17; // (SDL counts its own requests up from 0)
    private static final String ROM = "rom"; // the asset in recompa.json

    private static native void lifecycle(boolean resumed, float refreshHz);
    private static native void recompaInstalled(boolean installed);
    private static native void recompaRom(String uri, boolean asked);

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
        recompaInstalled(RecompaSdk.isRecompaInstalled(this));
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

    // ---- called from native code ----

    public void checkRelease(boolean automatic) { ReleaseCheck.start(getApplicationContext(), automatic); }

    public int thermalStatus() {
        PowerManager power = getSystemService(PowerManager.class);
        return power == null ? -1 : power.getCurrentThermalStatus();
    }

    public void requestRecompa() {
        runOnUiThread(() -> {
            if (!RecompaSdk.requestAsset(this, ROM, PICK_RECOMPA)) recompaRom(null, true);
        });
    }

    // ---- the ROM from the Recompa app; the launcher imports and checks it ----

    private static boolean isContent(RecompaAsset asset) {
        return asset != null && "content".equals(asset.getUri().getScheme());
    }

    private void receiveFromRecompa(Intent intent) {
        if (mBrokenLibraries) return;
        try {
            RecompaLaunch launch = RecompaSdk.launch(intent);
            RecompaAsset rom = launch == null ? null : launch.asset(ROM);
            if (isContent(rom)) recompaRom(rom.getUri().toString(), false);
        } catch (RuntimeException e) { // (extras another app made up)
            android.util.Log.w("diaulos", "Recompa launch ignored", e);
        }
    }

    private void recompaPicked(int result, Intent data) {
        RecompaPick pick = RecompaSdk.pickResult(result, data);
        if (isContent(pick.getAsset())) recompaRom(pick.getAsset().getUri().toString(), true);
        else if (!RecompaProtocol.ERROR_CANCELLED.equals(pick.getError())) recompaRom(null, true);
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
