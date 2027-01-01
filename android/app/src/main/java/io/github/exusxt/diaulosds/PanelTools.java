package io.github.exusxt.diaulosds;

import android.graphics.Canvas;
import android.os.Handler;
import android.os.Looper;
import java.util.concurrent.Executor;
import java.util.concurrent.Executors;

// The Tools tab: sound, OLED black, frame rate, memory and the diagnostics. It measures only while it is open.
// Its native half is src/port/ds/tools.cpp.
final class PanelTools {
    private static native int[] settings();
    private static native void change(int key, int value);
    private static native int[] metrics();
    static native byte[] report();

    static final Executor WORKER = Executors.newSingleThreadExecutor();

    // Kept in line with kKeys in tools.cpp; 0 to 4 are the volumes
    private static final int VOLUMES = 5, SOUND = 5, MUTE = 6, DELAY = 7, OLED = 8;
    private static final int[] DELAYS = { 1, 0, 2 }; // short, normal, long
    private static final int TEXT = 0xffe6e9ee, GOLD = 0xfff0b429, DIM = 0xffa4afbe;

    private final Handler ui = new Handler(Looper.getMainLooper());
    private final BattlePanel.Board board;
    private final int[] values = settings();
    private int fps = -1, memory = -1;
    private long nextSample;
    private boolean sampling;

    PanelTools(BattlePanel.Board board) { this.board = board; }

    void update(long now) {
        if (sampling || now < nextSample) return;
        nextSample = now + 1000;
        sampling = true;
        WORKER.execute(() -> {
            int[] m = metrics();
            ui.post(() -> {
                sampling = false;
                if (!board.isAttachedToWindow() || m == null) return;
                fps = m[0];
                memory = m[1];
                board.invalidate();
            });
        });
    }

    private void set(int key, int value) {
        if (values[key] == value) return;
        change(key, value);
        values[key] = value;
    }

    private void toggle(Pokedex tabs, Canvas c, int key, String title, float y, float h) {
        boolean on = values[key] != 0;
        tabs.button(c, 459, y, 327, h, (on ? "✓  " : "○  ") + title, on, () -> set(key, on ? 0 : 1));
    }

    void draw(Pokedex tabs, Canvas c, float bottom) {
        String[] words = Words.TOOLS[board.language()];
        board.label(c, "FPS   " + (fps < 0 ? "—" : fps), 26, 41, 160, 29, GOLD);
        board.label(c, "RAM   " + (memory < 0 ? "—" : memory + " MiB"), 197, 41, 246, 26, TEXT);
        tabs.button(c, 459, 10, 327, 60, words[11], false, () -> board.activity.exportDiagnostics(words[12], words[13]));
        float step = (bottom - 88) / VOLUMES, h = Math.min(60, step - 10);
        for (int i = 0; i < VOLUMES; i++) {
            int key = i;
            float y = 88 + i * step;
            board.label(c, words[i], 22, y + h / 2, 135, 23, TEXT);
            tabs.button(c, 164, y, 78, h, "−", false, () -> set(key, Math.max(0, values[key] - 5)));
            board.label(c, values[i] + "%", 258, y + h / 2, 76, 23, GOLD);
            tabs.button(c, 340, y, 78, h, "+", false, () -> set(key, Math.min(100, values[key] + 5)));
        }
        toggle(tabs, c, SOUND, words[5], 88, h);
        toggle(tabs, c, MUTE, words[6], 88 + step, h);
        board.label(c, words[7], 459, 88 + 2 * step + h * .7f, 320, 22, DIM);
        for (int i = 0; i < 3; i++) {
            int delay = DELAYS[i];
            tabs.button(c, 459 + i * 111, 88 + 3 * step, 105, h, words[8 + i], values[DELAY] == delay, () -> set(DELAY, delay));
        }
        toggle(tabs, c, OLED, "OLED", 88 + 4 * step, h);
    }
}
