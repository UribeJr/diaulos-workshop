package io.github.exusxt.diaulosds;

import android.app.Presentation;
import android.content.Context;
import android.graphics.*;
import android.hardware.display.DisplayManager;
import android.os.*;
import android.util.LruCache;
import android.view.*;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import org.json.JSONArray;
import org.json.JSONException;

// The lower screen: a Presentation on the device's second display. It draws what the game published last
// (src/port/ds/panel.cpp) and sends touches back as action numbers.
final class BattlePanel extends Presentation {
    private static native int setting();
    private static native boolean oledEnabled();
    private static native byte[] info();
    private static native byte[] snapshot();
    private static native int[] icon(int species);
    private static native byte[] catalog(int version);
    private static native void visible(boolean on);
    private static native void press(int code);
    static native void cry(int species);
    private static native void timing(long ns, boolean frame);

    static final class Displays implements DisplayManager.DisplayListener {
        private final DiaulosDsActivity activity;
        private final Handler handler = new Handler(Looper.getMainLooper());
        private final Runnable refresh = this::update;
        private DisplayManager manager;
        private BattlePanel panel;
        private PanelLayout side; // beside the game, on devices with one screen

        Displays(DiaulosDsActivity activity) { this.activity = activity; }

        void start() {
            if (manager != null) return;
            manager = activity.getSystemService(DisplayManager.class);
            manager.registerDisplayListener(this, handler);
            update();
        }

        void stop() {
            if (manager != null) manager.unregisterDisplayListener(this);
            manager = null;
            handler.removeCallbacks(refresh);
            close();
            if (side != null) side.empty(); // its place stays, so the game's picture keeps its size
        }

        private void close() {
            if (panel != null) panel.dismiss();
            panel = null;
        }

        private void update() {
            if (manager == null || activity.isFinishing()) return;
            // The launcher can switch the lower screen on and off at any time
            handler.removeCallbacks(refresh);
            handler.postDelayed(refresh, 500);
            if (setting() != 1) {
                close();
                return;
            }
            if (TouchPad.split() != 0) {
                close();
                if (side == null) side = activity.addPanel();
                side.fill(activity);
                return;
            }
            Display target = null;
            int main = activity.getWindowManager().getDefaultDisplay().getDisplayId();
            for (Display d : manager.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION)) {
                if (d.isValid() && d.getState() != Display.STATE_OFF && d.getDisplayId() != main) {
                    target = d;
                    break;
                }
            }
            if (target != null && panel != null && panel.isShowing() && panel.touch == TouchPad.enabled() &&
                target.getDisplayId() == panel.getDisplay().getDisplayId()) return;
            close();
            if (target == null) return;
            try {
                panel = new BattlePanel(activity, target);
                panel.show();
            } catch (WindowManager.InvalidDisplayException | WindowManager.BadTokenException e) {
                close();
            }
        }

        @Override public void onDisplayAdded(int id) { update(); }
        @Override public void onDisplayChanged(int id) { update(); }
        @Override public void onDisplayRemoved(int id) { update(); }
    }

    private final boolean touch = TouchPad.enabled();

    private BattlePanel(DiaulosDsActivity activity, Display display) {
        super(activity, display);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE); // the game keeps the controller
        PanelLayout content = new PanelLayout(getContext(), false);
        content.fill(activity);
        setContentView(content);
    }

    // The snapshot's fields (the snapshot function in panel.cpp)
    static final class Field {
        static final int PICK = 0, TEAM = 1, MOVES = 2, FOE = 3, OPTIONS = 4, STAGES = 5, HELPER = 6, KO = 7,
            LOCK = 8, HELD = 9, FIGHT = 10;
        // the question after a KO; its first field is KO_ASK or KO_PARTY
        static final int KO_SPECIES = 1, KO_NAME = 2, KO_ADVICE = 3, KO_RAISED = 4;
        // a team entry
        static final int NAME = 0, LEVEL = 1, HP = 2, MAX = 3, STATUS = 4, ACTIVE = 5, SPECIES = 6, ACTION = 7, ORDER = 8,
            GENDER = 9, ITEM = 10;
        // a move
        static final int MOVE_PP = 1, MOVE_TYPE = 2, MOVE_ACTION = 3, MOVE_MATCHUP = 4, MOVE_TYPE_NAME = 5,
            MOVE_POWER = 6, MOVE_ACCURACY = 7, MOVE_TEXT = 8, MOVE_BLOCKED = 9;
        // the opponent
        static final int FOE_HP = 1, FOE_MAX = 2, FOE_STATUS = 3, FOE_TYPES = 4, FOE_TYPE_IDS = 6, FOE_CARD = 8,
            FOE_GENDER = 9, FOE_LEVEL = 10, FOE_ITEM = 11, FOE_SPECIES = 12;
    }

    static final class Board extends View implements Runnable {
        // The page is laid out 800 wide, as high as the display's shape makes it.
        private static final float WIDTH = 800, MARGIN = 16, GAP = 10;
        static final int TEXT = 0xffe6e9ee, DIM = 0xffa4afbe, GOLD = 0xfff0b429, ORANGE = 0xffff9269;
        static final int CARD = 0xff1a1f27;
        private static final int GREEN = 0xff45c36a, RED = 0xffe5484d, MALE = 0xff67abff, FEMALE = 0xffff77a3;
        // by hu_type: Normal to Ghost, Steel, Fire to Dark, Fairy, ???
        private static final int[] TYPES = { 0xb7b8a4, 0xe56448, 0xb6abff, 0xd18edb, 0xe6bc79, 0xcbbb74, 0xa9ce42, 0x998ad2,
            0xaabbd1, 0xff8848, 0x67abff, 0x80ce68, 0xffd452, 0xff77a3, 0x7be2e2, 0x957bff, 0xaa9587, 0xf5ace4, 0x8b95a3 };
        private static final String[] MOVE_KEYS = { "C▲", "C▶", "C▼", "C◀" };
        static final String[] PICK_KEYS = { "B", "C◀", "C▲", "A", "C▼", "C▶" };
        private static final String[] STATUS = { "", "SLP", "PSN", "TOX", "PAR", "FRZ", "BRN" };
        private static final int FOE_BAR = 6;
        private static final int ACTIONS = TeamPanel.FOE + 6; // DS_* in panel.h
        private static final int NOT_PICKING = -1, PICK_ORDER = 1, PICK_CONFIRM = 2, PICK_LEVELS = 3;
        private static final int MOVE = 10, PASS = 14, NO_MOVES = 8; // (NO_MOVES: DS_LOCK_NO_MOVES)
        private static final int STAY = 26, CHANGE = 27, KO_PARTY = 2;
        private static final int TAKE_BACK = 36, ACCEPT = 37, REFUSE = 38;
        private static final long STARTED = SystemClock.elapsedRealtime();

        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private final Typeface medium = Typeface.create("sans-serif-medium", Typeface.NORMAL);
        private final RectF[] hits = new RectF[ACTIONS];
        private final LruCache<Integer, Bitmap> icons = new LruCache<>(32);
        private final PanelOptions.Bar[] bars = new PanelOptions.Bar[7];
        private final SwitchConfirmation confirmation = new SwitchConfirmation();
        final DiaulosDsActivity activity;
        private final TeamPanel helper = new TeamPanel(this);
        private final TeamPick pick = new TeamPick(this); // the team entry screen
        private final BattleHints hints = new BattleHints(this);
        private boolean pickTouch;
        private byte[] last;
        private JSONArray data;
        private boolean running, oled, missingIcon;
        private String rom = "";
        private int language, down;
        private String languageRom = ""; // its code, "" without one
        private int detail = -1; // the move whose page a long press opened
        private final Runnable inspect = this::inspect;
        private long nextTick, nextIcon;
        private Pokedex dex; // once the game has booted, null while switched off
        private boolean dexTouch;
        private final MiniGames mini = new MiniGames(this);
        private final PanelLayout layout;
        boolean tabPad;          // the controller has a tab here
        private boolean playing; // a battle, the team entry or a mini-game is on the panel
        private long quiet;

        Board(Context context, DiaulosDsActivity activity, PanelLayout layout) {
            super(context);
            this.layout = layout;
            this.activity = activity;
            p.setTypeface(medium);
        }

        @Override
        protected void onAttachedToWindow() {
            super.onAttachedToWindow();
            visible(true);
            post(this);
        }

        @Override
        protected void onDetachedFromWindow() {
            removeCallbacks(this);
            hints.clear();
            release();
            visible(false);
            super.onDetachedFromWindow();
        }

        // ---- the data ----

        @Override
        public void run() {
            long now = SystemClock.elapsedRealtime(), began = System.nanoTime();
            byte[] next = snapshot();
            if (!Arrays.equals(next, last)) {
                JSONArray before = data;
                last = next;
                data = parse(next);
                if (!sameChoices(before, data)) { // never confirm against another team or menu
                    confirmation.clear();
                    release();
                }
                if (data == null || data.optInt(Field.PICK) != NOT_PICKING) Arrays.fill(bars, null);
                hints.update(data == null ? null : data.optJSONArray(Field.FIGHT), dex == null ? null : dex.index());
                invalidate();
            }
            if (now >= nextTick) {
                nextTick = now + 1000;
                readInfo();
                if (data == null) invalidate();
            }
            if (missingIcon && now >= nextIcon) { // (the game loads them one by one)
                nextIcon = now + 250;
                invalidate();
            }
            if (dex != null) {
                JSONArray foe = data == null ? null : data.optJSONArray(Field.FOE);
                dex.opponent(foe == null ? 0 : foe.optInt(Field.FOE_SPECIES));
                dex.update(now);
            }
            if (dex != null && pick.poll(dex.index()) && data == null) invalidate();
            if (mini.poll()) invalidate();
            followGame(now);
            layout.updateHandheld(running,picking());
            if (oled != oledEnabled()) {
                oled = !oled;
                invalidate();
                layout.redraw();
            }
            if (confirmation.expire(now)) invalidate();
            postDelayed(this, mini.active() ? 100 : data == null && !picking() ? 150 : 50);
            timing(System.nanoTime() - began, false);
        }

        private boolean picking() { return data == null && dex != null && pick.active(); }

        void openWorkshop() { if (picking()) pick.openWorkshop(); }

        // In the menus the controller is in front. Battles, the team entry and the mini-games come to the front by
        // themselves, and for a moment take no taps, which were still meant for the controller.
        private void followGame(long now) {
            layout.showGame(mini.playing(), mini.menu());
            if (!tabPad) return;
            boolean next = data != null || picking() || mini.active();
            if (next != playing) {
                playing = next;
                if (dex != null && dex.follow(next)) {
                    quiet = now + 400;
                    release();
                    confirmation.clear();
                    invalidate();
                }
            }
            layout.showPad(dex == null ? data == null : dex.padOpen(), dex != null && !dex.open(), dex != null);
        }

        // START goes on from a mini-game's instructions, so no pause menu follows.
        boolean startsGame() { return mini.helps(); }

        private static JSONArray parse(byte[] bytes) {
            if (bytes == null) return null;
            try {
                return new JSONArray(new String(bytes, StandardCharsets.UTF_8));
            } catch (JSONException e) {
                return null;
            }
        }

        private void readInfo() {
            JSONArray info = parse(info());
            if (info == null) return;
            running = info.optBoolean(0);
            readCatalog();
            rom = info.optString(1);
            int now = Words.index(info.optString(2));
            String official = info.optString(3);
            if (now != language || !official.equals(languageRom)) {
                language = now;
                languageRom = official;
                invalidate();
            }
        }

        private void readCatalog() {
            JSONArray root = parse(catalog(dex == null ? 0 : dex.version()));
            if (root == null) return;
            try {
                DexIndex index = new DexIndex(root);
                if (dex == null) dex = new Pokedex(this, index, tabPad && data == null);
                else dex.update(index);
                last = null; // (read again what was published before the Pokédex was there)
                invalidate();
            } catch (JSONException e) {
                android.util.Log.e("DiaulosDS", "Pokédex", e);
            }
        }

        // HP running down must not take back a first tap; other Pokémon or other possible actions must.
        private static boolean sameChoices(JSONArray a, JSONArray b) {
            if (a == null || b == null) return a == b;
            if (a.optInt(Field.PICK) != b.optInt(Field.PICK) ||
                (a.optJSONArray(Field.KO).length() == 0) != (b.optJSONArray(Field.KO).length() == 0)) return false;
            JSONArray x = a.optJSONArray(Field.TEAM), y = b.optJSONArray(Field.TEAM);
            if (x.length() != y.length()) return false;
            for (int i = 0; i < x.length(); i++) {
                JSONArray m = x.optJSONArray(i), n = y.optJSONArray(i);
                if (m.optInt(Field.ACTION) != n.optInt(Field.ACTION) || m.optInt(Field.SPECIES) != n.optInt(Field.SPECIES) ||
                    m.optBoolean(Field.ACTIVE) != n.optBoolean(Field.ACTIVE)) return false;
            }
            return true;
        }

        private void inspect() {
            if (down < MOVE || down >= MOVE + 4) return;
            detail = down - MOVE;
            confirmation.clear();
            performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
            invalidate();
        }

        private void release() {
            removeCallbacks(inspect);
            detail = -1;
            down = 0;
        }

        private String word(String[] words) { return words[language]; }

        private boolean option(int flag) { return (data.optInt(Field.OPTIONS) & flag) != 0; }

        int language() { return language; }

        boolean oled() { return oled; }

        static int typeColor(int type) {
            return 0xff000000 | TYPES[type >= 0 && type < TYPES.length ? type : TYPES.length - 1];
        }

        // ---- drawing helpers ----

        float measure(String text, float size) {
            p.setTextSize(size);
            return p.measureText(text);
        }

        void ring(Canvas c, RectF b, int color) {
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(3);
            p.setColor(color);
            c.drawRoundRect(b, 12, 12, p);
            p.setStyle(Paint.Style.FILL);
        }

        // The place in the battle order
        void badge(Canvas c, int number, float x, float y, float radius) {
            p.setColor(GREEN);
            c.drawCircle(x, y, radius, p);
            String n = Integer.toString(number);
            label(c, n, x - measure(n, radius * 1.25f) / 2, y, 40, radius * 1.25f, 0xff0b1a12);
        }

        // One line, vertically centered on y and shrunk to fit w; returns its width
        float label(Canvas c, String text, float x, float y, float w, float size, int color) {
            p.setTextSize(size);
            p.setColor(color);
            float width = p.measureText(text);
            if (width > w && w > 0) {
                p.setTextSize(size * w / width);
                width = w;
            }
            c.drawText(text, x, y - (p.descent() + p.ascent()) / 2, p);
            return width;
        }

        void right(Canvas c, String text, float x, float y, float w, float size, int color) {
            p.setTextSize(size);
            label(c, text, x - Math.min(w, p.measureText(text)), y, w, size, color);
        }

        void center(Canvas c, String text, RectF b, float size, int color) {
            p.setTextSize(size);
            float w = b.width() - 16;
            label(c, text, b.centerX() - Math.min(w, p.measureText(text)) / 2, b.centerY(), w, size, color);
        }

        void bar(Canvas c, float x, float y, float w, float h, int color) {
            p.setColor(color);
            c.drawRoundRect(x, y, x + w, y + h, h / 2, h / 2, p);
        }

        void surface(Canvas c, RectF b, boolean active, boolean pressed) { surface(c, b, CARD, active, pressed); }

        void surface(Canvas c, RectF b, int color, boolean active, boolean pressed) {
            int fill = pressed ? 0xff374658 : active ? 0xff193b30 : color;
            if (oled) fill = pressed ? 0xff203446 : active ? 0xff062117 : Color.BLACK;
            p.setColor(fill);
            c.drawRoundRect(b, 12, 12, p);
            if (!oled) return;
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(1.5f);
            p.setColor(pressed ? 0xff89b9e8 : active ? GREEN : 0xff394657);
            c.drawRoundRect(b, 12, 12, p);
            p.setStyle(Paint.Style.FILL);
        }

        void box(Canvas c, RectF b, int action, boolean active) {
            surface(c, b, active, action != 0 && down == action);
            if (action > 0 && action < ACTIONS) hits[action] = b;
        }

        void picture(Canvas c, int species, float left, float mid, float size) {
            Bitmap bitmap = icons.get(species);
            if (bitmap == null && species != 0) {
                int[] pixels = icon(species);
                if (pixels == null) {
                    missingIcon = true;
                    return;
                }
                bitmap = Bitmap.createBitmap(pixels, 1, pixels[0], pixels[0], (pixels.length - 1) / pixels[0],
                                             Bitmap.Config.ARGB_8888);
                icons.put(species, bitmap);
            }
            if (bitmap != null) c.drawBitmap(bitmap, null, new RectF(left, mid - size / 2, left + size, mid + size / 2), p);
        }

        // A name with its gender mark
        private void name(Canvas c, String name, int gender, float x, float y, float w, float size, int color) {
            float width = label(c, name, x, y, gender == 0 ? w : w - size, size, color);
            if (gender != 0) label(c, gender == 1 ? "♂" : "♀", x + width + 6, y, size, size, gender == 1 ? MALE : FEMALE);
        }

        private static String status(int status) { return status > 0 && status < STATUS.length ? STATUS[status] : ""; }

        private void health(Canvas c, int slot, String key, int hp, int max, float x, float y, float width) {
            float goal = Math.min(1, hp / (float) Math.max(1, max)), shown = goal;
            if (option(PanelOptions.ANIMATE)) {
                if (bars[slot] == null) bars[slot] = new PanelOptions.Bar();
                shown = bars[slot].update(key + "/" + max, goal, SystemClock.uptimeMillis());
                if (Math.abs(shown - goal) > .0001f) postInvalidateOnAnimation();
            }
            meter(c, x, y, width, shown, shown > .5 ? GREEN : shown > .2 ? GOLD : RED);
        }

        void meter(Canvas c, float x, float y, float width, float shown, int color) {
            p.setColor(0xff394657);
            c.drawRoundRect(x, y, x + width, y + 10, 5, 5, p);
            if (shown <= 0) return;
            p.setColor(color);
            c.drawRoundRect(x, y, x + width * Math.min(1, shown), y + 10, 5, 5, p);
        }

        // The Control Stick, as a sign
        void stick(Canvas c, float x, float y) {
            p.setColor(DIM);
            c.drawCircle(x, y, 16, p);
            p.setColor(TEXT);
            c.drawCircle(x, y, 9, p);
        }

        // ---- the pages ----

        @Override
        protected void onDraw(Canvas c) {
            long began = System.nanoTime();
            page(c);
            timing(System.nanoTime() - began, true);
        }

        private void page(Canvas c) {
            Arrays.fill(hits, null);
            missingIcon = false;
            c.drawColor(oled ? Color.BLACK : 0xff12161d);
            if (getWidth() == 0) return;
            float scale = getWidth() / WIDTH, height = getHeight() / scale;
            c.scale(scale, scale);
            if (dex != null && dex.tabs()) {
                dex.draw(c, height, word(data != null ? Words.BATTLE : picking() ? Words.PICK_TITLE :
                    mini.active() ? Words.MINI_GAME : Words.HOME));
                if (dex.open()) return;
                height -= Pokedex.BAR - MARGIN / 2;
            }
            if (data == null && !picking() && mini.active()) {
                mini.draw(c, height - layout.taken());
                return;
            }
            if (tabPad) height -= PadKeys.LINE;
            if (picking()) pick.draw(c, height);
            else if (data == null) idle(c, height);
            else if (data.optInt(Field.PICK) != NOT_PICKING) order(c, height);
            else battle(c, height);
        }

        private void idle(Canvas c, float height) {
            // Two stacked screens; the upper one holds the double track that gave the race its name.
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(6);
            p.setColor(0xff54d68a);
            c.drawRoundRect(42, 44, 124, 91, 11, 11, p);
            c.drawLine(104, 60, 72, 60, p);
            c.drawArc(64, 60, 80, 76, 90, 180, false, p);
            c.drawLine(72, 76, 104, 76, p);
            p.setColor(GOLD);
            c.drawRoundRect(42, 104, 124, 135, 9, 9, p);
            p.setStyle(Paint.Style.FILL);
            p.setTypeface(Typeface.create("sans-serif-black", Typeface.ITALIC));
            float width = label(c, "DIAULOS", 146, 89, 300, 60, TEXT);
            label(c, "DS", 146 + width + 16, 89, 90, 60, GOLD);
            p.setTypeface(medium);
            String clock = android.text.format.DateFormat.getTimeFormat(getContext()).format(new java.util.Date());
            p.setColor(0xff303a46);
            c.drawRect(40, 170, 760, 172, p);
            float mid = 172 + (height - 172 - 190) / 2;
            p.setTextSize(120);
            float w = Math.min(700, p.measureText(clock));
            label(c, clock, (WIDTH - w) / 2, mid, 700, 120, TEXT);
            long seconds = (SystemClock.elapsedRealtime() - STARTED) / 1000;
            String elapsed = String.format(java.util.Locale.ROOT, "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
            String[][] cells = { { word(Words.SESSION), elapsed }, { "ROM", running ? rom : "Launcher" },
                languageRom.isEmpty()
                    ? new String[] { word(Words.TEXT), Words.languageName(language) }
                    : new String[] { word(Words.LANGUAGE_ROM), Words.languageName(Words.index(languageRom)) } };
            for (int i = 0; i < 3; i++) {
                float x = 40 + i * 245;
                box(c, new RectF(x, height - 170, x + 230, height - 40), 0, false);
                label(c, cells[i][0], x + 22, height - 132, 186, 24, DIM);
                label(c, cells[i][1], x + 22, height - 84, 186, 32, TEXT);
            }
        }

        private void order(Canvas c, float height) {
            int state = data.optInt(Field.PICK);
            JSONArray team = data.optJSONArray(Field.TEAM);
            DexIndex index = dex == null ? null : dex.index();
            boolean help = option(PanelOptions.TEAM) && helper.load(data, data.optJSONArray(Field.HELPER), team, index);
            if (state == PICK_CONFIRM || state == PICK_LEVELS) {
                boolean confirm = state == PICK_CONFIRM;
                label(c, word(confirm ? Words.READY : Words.LEVELS), 24, 50, confirm ? 420 : 570, 28, confirm ? TEXT : GOLD);
                button(c, new RectF(confirm ? 464 : 624, 14, confirm ? 614 : 784, 86), REFUSE, "B", word(Words.BACK), false);
                if (confirm) button(c, new RectF(624, 14, 784, 86), ACCEPT, "A", word(Words.YES), true);
            } else {
                if (help) {
                    helper.header(c, index);
                } else {
                    float width = label(c, "DIAULOS", 24, 50, 200, 28, TEXT);
                    label(c, "DS", 24 + width + 9, 50, 60, 28, GOLD);
                }
                if (state == PICK_ORDER) button(c, new RectF(624, 14, 784, 86), TAKE_BACK, "L", word(Words.BACK), false);
            }
            if (help) {
                helper.draw(c, team, index, height);
                return;
            }
            float top = 100, h = (height - top - MARGIN + GAP) / 3;
            for (int i = 0; i < team.length() && i < 6; i++) {
                JSONArray a = team.optJSONArray(i);
                float x = MARGIN + i % 2 * 389, y = top + i / 2 * h, bottom = y + h - GAP;
                int number = a.optInt(Field.ORDER);
                box(c, new RectF(x, y, x + 379, bottom), a.optInt(Field.ACTION), number > 0);
                float size = Math.min(92, h * .55f), text = x + size + 22;
                picture(c, a.optInt(Field.SPECIES), x + 10, y + 16 + size / 2, size);
                name(c, a.optString(Field.NAME), a.optInt(Field.GENDER), text, y + 34, x + 300 - text, 26, TEXT);
                right(c, PICK_KEYS[i], x + 363, y + 34, 60, 22, GOLD);
                label(c, "Lv. " + a.optInt(Field.LEVEL), text, y + 70, 100, 21, DIM);
                label(c, a.optString(Field.ITEM), text, y + 102, x + 363 - text, 20, DIM);
                if (number > 0) badge(c, number, x + 341, bottom - 30, 20);
            }
        }

        private void button(Canvas c, RectF b, int action, String key, String text, boolean active) {
            box(c, b, action, active);
            float width = label(c, key, b.left + 18, b.centerY(), 40, 26, GOLD);
            label(c, text, b.left + 30 + width, b.centerY(), b.right - b.left - 44 - width, 24, TEXT);
        }

        private float opponent(Canvas c) {
            JSONArray foe = data.optJSONArray(Field.FOE);
            if (foe.length() == 0) {
                bars[FOE_BAR] = null;
                float width = label(c, "DIAULOS", 24, 38, 200, 24, TEXT);
                label(c, "DS", 24 + width + 8, 38, 60, 24, GOLD);
                return 74;
            }
            label(c, "VS", 24, 32, 42, 20, DIM);
            name(c, foe.optString(0), foe.optInt(Field.FOE_GENDER), 70, 32, 250, 26, TEXT);
            label(c, "Lv. " + foe.optInt(Field.FOE_LEVEL), 334, 32, 80, 20, DIM);
            float x = 70 + label(c, foe.optString(Field.FOE_TYPES), 70, 68, 150, 21, typeColor(foe.optInt(Field.FOE_TYPE_IDS)));
            String second = foe.optString(Field.FOE_TYPES + 1);
            if (!second.isEmpty()) {
                x += 10 + label(c, "/", x + 10, 68, 20, 21, DIM);
                x += 10 + label(c, second, x + 10, 68, 150, 21, typeColor(foe.optInt(Field.FOE_TYPE_IDS + 1)));
            }
            int hp = foe.optInt(Field.FOE_HP), max = foe.optInt(Field.FOE_MAX);
            health(c, FOE_BAR, foe.optString(0) + foe.optInt(Field.FOE_CARD), hp, max, 424, 27, 280);
            label(c, status(foe.optInt(Field.FOE_STATUS)), 720, 32, 62, 20, GOLD);
            label(c, foe.optString(Field.FOE_ITEM), 424, 68, 340, 20, DIM); // (once a battle message has named it)
            return 98;
        }

        private void battle(Canvas c, float height) {
            JSONArray team = data.optJSONArray(Field.TEAM), moves = data.optJSONArray(Field.MOVES);
            float top = stages(c, opponent(c)), bottom = height - MARGIN;
            float h = (bottom - top + GAP) / Math.max(3, team.length());
            JSONArray ko = data.optJSONArray(Field.KO);
            int advised = ko.length() == 0 ? hints.change() : TeamPanel.advised(ko, team);
            for (int i = 0; i < team.length() && i < 6; i++) {
                member(c, team.optJSONArray(i), i, top + i * h, h - GAP);
                if (i != advised) continue;
                ring(c, new RectF(MARGIN, top + i * h, 395, top + i * h + h - GAP), GOLD);
                if (ko.length() == 0) star(c, 34, top + i * h + 22, true);
            }
            if (ko.length() > 0) {
                question(c, ko, team, advised, top, bottom);
                return;
            }
            int lock = data.optInt(Field.LOCK), best = hints.move();
            if (lock > 0) bottom = lock(c, lock, bottom);
            h = (bottom - top + GAP) / 4;
            for (int k = 0; k < moves.length(); k++) {
                JSONArray a = moves.optJSONArray(k);
                String name = a.optString(0);
                if (name.isEmpty()) continue;
                float y = top + k * h, end = y + h - GAP;
                int color = typeColor(a.optInt(Field.MOVE_TYPE)), action = a.optInt(Field.MOVE_ACTION);
                // (a move that cannot be chosen now can still be read)
                box(c, new RectF(405, y, 784, end), action != 0 || option(PanelOptions.DETAILS) ? MOVE + k : 0, false);
                p.setColor(color);
                c.drawRoundRect(405, y + 14, 411, end - 14, 3, 3, p);
                label(c, MOVE_KEYS[k], 430, y + h * .27f, 80, 22, color);
                right(c, a.optInt(Field.MOVE_PP) + " PP", 766, y + h * .27f, 110, 22, a.optInt(Field.MOVE_PP) == 0 ? RED : DIM);
                boolean blocked = a.optBoolean(Field.MOVE_BLOCKED);
                p.setStrikeThruText(blocked);
                label(c, name, 430, y + h * .62f, blocked ? 210 : 306, 31, action != 0 ? TEXT : DIM);
                p.setStrikeThruText(false);
                if (blocked) right(c, word(Words.BLOCKED), 766, y + h * .62f, 110, 22, ORANGE);
                if (k == best && action != 0) { // pale when a switch is better still
                    if (advised < 0) ring(c, new RectF(405, y, 784, end), GOLD);
                    star(c, 756, y + h * .62f, advised < 0);
                }
                int matchup = a.optInt(Field.MOVE_MATCHUP, -1);
                if (option(PanelOptions.MATCHUP)) {
                    label(c, PanelOptions.matchup(matchup), 540, y + h * .27f, 90, 24, matchupColor(matchup));
                }
            }
            if (detail >= 0 && detail < moves.length()) description(c, height, moves.optJSONArray(detail));
        }

        private void star(Canvas c, float x, float y, boolean best) {
            label(c, best ? "★" : "☆", x - 13, y, 30, 26, best ? GOLD : DIM);
        }

        // Below the moves: why none can be chosen and, if the game waits for an order, a button that goes on
        private float lock(Canvas c, int lock, float bottom) {
            boolean waits = lock >= BattleHints.GOES_ON;
            float top = bottom - (waits ? 112 : 40);
            String[] reasons = Words.LOCKS[language];
            if (lock <= reasons.length) label(c, reasons[lock - 1], 412, top + 18, 366, 23, ORANGE);
            if (waits) {
                button(c, new RectF(405, top + 40, 784, bottom), PASS, "A", word(lock == NO_MOVES ? Words.STRUGGLE : Words.GO_ON), true);
            }
            return top - GAP;
        }

        // Instead of the moves: stay in or switch, before the opponent's next Pokémon comes in. Only the highlight
        // follows the advice, both answers always work
        private void question(Canvas c, JSONArray ko, JSONArray team, int advised, float top, float bottom) {
            String next = ko.optString(Field.KO_NAME);
            float y = top;
            if (!next.isEmpty()) {
                picture(c, ko.optInt(Field.KO_SPECIES), 408, top + 32, 64);
                float width = label(c, word(Words.NEXT), 480, top + 32, 110, 22, DIM);
                label(c, next, 480 + width + 10, top + 32, 294 - width, 27, GOLD);
                y += 68;
            }
            label(c, word(Words.CHANGE_QUESTION), 412, y + 24, 366, 27, TEXT);
            y += 54;
            float notes = advised < 0 ? 0 : 124, h = Math.min(120, (bottom - y - notes - GAP) / 2);
            boolean party = ko.optInt(0) == KO_PARTY, stay = advised >= 0 && team.optJSONArray(advised).optBoolean(Field.ACTIVE);
            button(c, new RectF(405, y, 784, y + h), STAY, "A", word(Words.STAY), stay);
            y += h + GAP;
            button(c, new RectF(405, y, 784, y + h), party ? 0 : CHANGE, party ? "←" : "B", word(Words.CHANGE), advised >= 0 && !stay);
            y += h + GAP;
            if (advised >= 0) helper.advice(c, ko, team, advised, new RectF(405, y, 784, Math.min(bottom, y + 114)));
        }

        static int matchupColor(int tenths) { return tenths > 10 ? GREEN : tenths < 10 ? 0xffff9269 : DIM; }

        // The changed stats of both sides, on a line of their own while there are any; returns where the cards begin
        private float stages(Canvas c, float top) {
            if (!option(PanelOptions.STAGES)) return top;
            JSONArray both = data.optJSONArray(Field.STAGES);
            String mine = stages(both.optJSONArray(0)), other = stages(both.optJSONArray(1));
            if (mine.isEmpty() && other.isEmpty()) return top;
            label(c, mine, 24, top + 6, 366, 20, GREEN);
            if (!other.isEmpty()) label(c, "VS  " + other, 410, top + 6, 370, 20, GOLD);
            return top + 28;
        }

        private String stages(JSONArray values) {
            StringBuilder text = new StringBuilder();
            for (int i = 0; i < 7; i++) {
                int n = values.optInt(i);
                if (n != 0) text.append(Words.STATS[language][i]).append(n > 0 ? "+" : "").append(n).append("  ");
            }
            return text.toString().trim();
        }

        // Over the battle page for as long as the finger stays down
        private void description(Canvas c, float height, JSONArray move) {
            p.setColor(0xb0000000);
            c.drawRect(0, 0, WIDTH, height, p);
            float top = 60, bottom = height - 40;
            box(c, new RectF(44, top, 756, bottom), 0, false);
            label(c, move.optString(0), 76, top + 50, 430, 36, TEXT);
            right(c, move.optString(Field.MOVE_TYPE_NAME), 724, top + 50, 200, 27, typeColor(move.optInt(Field.MOVE_TYPE)));
            int power = move.optInt(Field.MOVE_POWER), accuracy = move.optInt(Field.MOVE_ACCURACY);
            int matchup = move.optInt(Field.MOVE_MATCHUP, -1);
            label(c, word(Words.POWER) + "  " + (power > 1 ? power : "—"), 76, top + 108, 200, 25, DIM);
            label(c, word(Words.ACCURACY) + "  " + (accuracy > 0 ? accuracy + "%" : "—"), 292, top + 108, 230, 25, DIM);
            if (option(PanelOptions.MATCHUP) && matchup >= 0) {
                right(c, word(Words.EFFECT) + "  " + PanelOptions.matchup(matchup), 724, top + 108, 190, 25, matchupColor(matchup));
            }
            android.text.TextPaint paint = new android.text.TextPaint(p);
            paint.setColor(TEXT);
            String body = move.optString(Field.MOVE_TEXT).replace('\n', ' ');
            android.text.StaticLayout layout;
            int size = 29;
            do {
                paint.setTextSize(size--);
                layout = android.text.StaticLayout.Builder.obtain(body, 0, body.length(), paint, 648).build();
            } while (layout.getHeight() > bottom - top - 170 && size > 12);
            c.save();
            c.translate(76, top + 150);
            layout.draw(c);
            c.restore();
        }

        // A move can be pressed for its page without being usable.
        private boolean usable(int action) {
            if (action < MOVE || action >= MOVE + 4) return true;
            JSONArray move = data == null ? null : data.optJSONArray(Field.MOVES).optJSONArray(action - MOVE);
            return move != null && move.optInt(Field.MOVE_ACTION) == action;
        }

        private void member(Canvas c, JSONArray a, int slot, float y, float h) {
            int action = a.optInt(Field.ACTION), hp = a.optInt(Field.HP), max = a.optInt(Field.MAX);
            boolean armed = confirmation.armed(action);
            box(c, new RectF(MARGIN, y, 395, y + h), action, armed || a.optBoolean(Field.ACTIVE));
            float size = Math.min(92, h * .7f), x = MARGIN + size + 20, mid = y + h / 2;
            String item = a.optString(Field.ITEM);
            boolean roomy = h >= 125 && !item.isEmpty(); // (six Pokémon leave two lines each)
            float line = Math.min(34, h * .28f), first = roomy ? mid - line * 1.25f : mid - line * .6f;
            picture(c, a.optInt(Field.SPECIES), MARGIN + 8, mid, size);
            name(c, a.optString(Field.NAME), a.optInt(Field.GENDER), x, first, 305 - x, 25, hp > 0 ? TEXT : DIM);
            right(c, "Lv. " + a.optInt(Field.LEVEL), 381, first, 76, 20, GOLD);
            if (armed) {
                label(c, word(Words.SWITCH), x, first + line * 1.2f, 381 - x, 21, GOLD);
                return;
            }
            float second = first + line * 1.2f;
            if (data.optBoolean(Field.HELD) && hp > 0 && !a.optBoolean(Field.ACTIVE)) {
                label(c, word(Words.HELD), x, second, 238 - x, 20, ORANGE);
            } else {
                health(c, slot, a.optString(Field.NAME) + a.optInt(Field.SPECIES), hp, max, x, second - 5, 238 - x);
            }
            String condition = status(a.optInt(Field.STATUS));
            right(c, hp + "/" + max + (condition.isEmpty() ? "" : "  " + condition), 381, second, 136, 20, DIM);
            if (roomy) label(c, item, x, second + line * 1.05f, 381 - x, 20, DIM);
        }

        // ---- touch ----

        private int hit(MotionEvent e) {
            float scale = getWidth() / WIDTH;
            for (int i = 1; i < hits.length; i++) {
                if (hits[i] != null && hits[i].contains(e.getX() / scale, e.getY() / scale)) return i;
            }
            return 0;
        }

        @Override
        public boolean onTouchEvent(MotionEvent e) {
            if (e.getActionMasked() == MotionEvent.ACTION_DOWN && SystemClock.elapsedRealtime() < quiet) return false;
            if (dex != null && dex.tabs()) {
                // A touch belongs to the page it began on
                float scale = getWidth() / WIDTH, x = e.getX() / scale, y = e.getY() / scale;
                if (e.getActionMasked() == MotionEvent.ACTION_DOWN) {
                    dexTouch = dex.open() || y >= getHeight() / scale - Pokedex.BAR;
                }
                if (dexTouch) {
                    release();
                    confirmation.clear();
                    switch (e.getActionMasked()) {
                        case MotionEvent.ACTION_DOWN: dex.start(x, y); break;
                        case MotionEvent.ACTION_MOVE: dex.move(x, y); break;
                        case MotionEvent.ACTION_UP:
                            if (dex.finish(x, y)) performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
                            break;
                        default: dex.cancel(); break;
                    }
                    invalidate();
                    return true;
                }
            }
            if (e.getActionMasked() == MotionEvent.ACTION_DOWN) pickTouch = picking();
            if (pickTouch) {
                float scale = getWidth() / WIDTH, x = e.getX() / scale, y = e.getY() / scale;
                release();
                switch (e.getActionMasked()) {
                    case MotionEvent.ACTION_DOWN: pick.start(x, y); break;
                    case MotionEvent.ACTION_MOVE: pick.move(x, y); break;
                    case MotionEvent.ACTION_UP:
                        if (picking() && pick.finish(x, y)) performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
                        break;
                    default: pick.cancel(); break;
                }
                invalidate();
                return true;
            }
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    release();
                    down = hit(e);
                    if (!confirmation.armed(down)) confirmation.clear();
                    if (down >= MOVE && down < MOVE + 4 && option(PanelOptions.DETAILS)) {
                        postDelayed(inspect, ViewConfiguration.getLongPressTimeout());
                    }
                    break;
                case MotionEvent.ACTION_MOVE:
                    if (detail < 0 && down != 0 && down != hit(e)) { // (the page stays while the finger moves)
                        release();
                        confirmation.clear();
                    }
                    break;
                case MotionEvent.ACTION_UP:
                    if (down >= TeamPanel.FOE) {
                        if (down == hit(e)) {
                            helper.tap(down);
                            performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
                        }
                    } else if (detail < 0 && down != 0 && down == hit(e) && usable(down)) {
                        boolean send = confirmation.accept(down, SystemClock.elapsedRealtime());
                        performHapticFeedback(send ? HapticFeedbackConstants.VIRTUAL_KEY : HapticFeedbackConstants.KEYBOARD_TAP);
                        if (send) press(down);
                    }
                    release();
                    break;
                case MotionEvent.ACTION_POINTER_DOWN:
                case MotionEvent.ACTION_CANCEL:
                    release();
                    confirmation.clear();
                    break;
                default:
                    break;
            }
            invalidate();
            return true;
        }
    }
}
