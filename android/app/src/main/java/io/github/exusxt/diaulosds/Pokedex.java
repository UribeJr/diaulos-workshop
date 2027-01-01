package io.github.exusxt.diaulosds;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.RectF;
import java.util.ArrayList;

// The tabs at the bottom of the lower screen and their pages: the Pokédex and the type chart, and
// the Tools tab. Only a cry and the sound settings reach the game.
final class Pokedex {
    static final float BAR = 64; // the tabs' height
    private static final int HOME = 0, LIST = 1, ENTRY = 2, SEARCH = 3, TYPES = 4, COMPARE = 5, TOOLS = 6,
        PAD = 7; // the controller, which TouchPad draws over the page
    private static final int TEXT = 0xffe6e9ee, DIM = 0xffa4afbe, GOLD = 0xfff0b429, GREEN = 0xff54d68a;
    private static final int COLUMNS = 3, KEYS = 40;

    private final BattlePanel.Board board;
    private final SharedPreferences prefs;
    private final boolean[] favorite = new boolean[DexIndex.COUNT + 1];
    private final ArrayList<RectF> buttons = new ArrayList<>();
    private final ArrayList<Runnable> actions = new ArrayList<>();
    private final PanelTools tools; // null while switched off
    private DexIndex index;
    private int screen, page, selected = 1, comparing, opponent, type, keyboard, pressed = -1;
    private boolean defense, follow, favoritesOnly, autoCry;
    private String query = "";

    // pad: the controller's tab is in front at first
    Pokedex(BattlePanel.Board board, DexIndex index, boolean pad) {
        this.board = board;
        this.index = index;
        if (pad) screen = PAD;
        prefs = board.getContext().getSharedPreferences("ds-dex", Context.MODE_PRIVATE);
        for (int i = 1; i <= DexIndex.COUNT; i++) favorite[i] = prefs.getBoolean("star" + i, false);
        autoCry = prefs.getBoolean("cry", false);
        tools = has(PanelOptions.TOOLS) ? new PanelTools(board) : null;
    }

    int version() { return index.version; }
    DexIndex index() { return index; }
    private boolean has(int option) { return (index.options & option) != 0; }
    boolean tabs() { return has(PanelOptions.DEX) || tools != null || board.tabPad; } // (the team helper alone needs no tabs)
    void update(long now) { if (screen == TOOLS) tools.update(now); }

    void update(DexIndex next) { // (other battle rules or another language)
        index = next;
        type = Math.min(type, index.types - 1);
        keyboard = 0;
        find();
    }

    boolean open() { return screen != HOME; }
    boolean padOpen() { return screen == PAD; }

    // A battle, the team entry or a mini-game begins or ends. The reference tabs stay open.
    boolean follow(boolean playing) {
        if (!board.tabPad || screen != (playing ? PAD : HOME)) return false;
        tab(playing ? HOME : PAD);
        return true;
    }

    void opponent(int species) {
        opponent = species > 0 && species <= DexIndex.COUNT ? species : 0;
        if (!follow || opponent == 0 || selected == opponent) return;
        selected = opponent;
        if (screen == ENTRY && autoCry) BattlePanel.cry(selected);
    }

    private String word(String[] words) { return words[board.language()]; }

    // ---- touch ----

    private int hit(float x, float y) {
        for (int i = 0; i < buttons.size(); i++) if (buttons.get(i).contains(x, y)) return i;
        return -1;
    }

    void cancel() { pressed = -1; }
    void start(float x, float y) { pressed = hit(x, y); }
    void move(float x, float y) { if (hit(x, y) != pressed) cancel(); }

    boolean finish(float x, float y) {
        int n = pressed;
        cancel();
        if (n < 0 || hit(x, y) != n) return false;
        actions.get(n).run();
        return true;
    }

    // ---- drawing ----

    void button(Canvas c, float x, float y, float w, float h, String title, boolean active, Runnable action) {
        RectF b = new RectF(x, y, x + w, y + h);
        board.surface(c, b, active, buttons.size() == pressed);
        buttons.add(b);
        actions.add(action);
        board.center(c, title, b, 22, active ? GREEN : TEXT);
    }

    // home: the first tab's name, for what the page behind it shows
    void draw(Canvas c, float height, String home) {
        buttons.clear();
        actions.clear();
        float y = height - BAR + 4, h = BAR - 12;
        int count = 1 + (has(PanelOptions.DEX) ? 2 : 0) + (tools != null ? 1 : 0) + (board.tabPad ? 1 : 0);
        float step = 786f / count, w = step - (count > 4 ? 9 : 14), x = 14;
        button(c, x, y, w, h, home, screen == HOME, () -> tab(HOME));
        if (board.tabPad) button(c, x += step, y, w, h, word(Words.PAD), screen == PAD, () -> tab(PAD));
        if (has(PanelOptions.DEX)) {
            boolean dex = screen == LIST || screen == ENTRY || screen == SEARCH || screen == COMPARE;
            button(c, x += step, y, w, h, "Pokédex", dex, () -> {
                tab(LIST);
                if (follow && opponent > 0) screen = ENTRY;
            });
            button(c, x += step, y, w, h, word(Words.TYPE_CHART), screen == TYPES, () -> tab(TYPES));
        }
        if (tools != null) button(c, x + step, y, w, h, word(Words.TOOLS_TAB), screen == TOOLS, () -> tab(TOOLS));
        float bottom = height - BAR - 6;
        switch (screen) {
            case LIST: list(c, bottom); break;
            case SEARCH: keyboard(c, bottom); break;
            case ENTRY: entry(c, bottom); break;
            case TYPES: chart(c, bottom); break;
            case COMPARE: comparison(c, bottom); break;
            case TOOLS: tools.draw(this, c, bottom); break;
            default: break;
        }
    }

    private void tab(int next) {
        if (comparing != 0) {
            comparing = 0;
            search("");
        }
        screen = next;
    }

    private void find() {
        index.search(query, favoritesOnly ? favorite : null, comparing);
        page = 0;
    }

    private void search(String text) {
        query = text;
        follow = false;
        find();
    }

    private void show(int species) {
        selected = species;
        follow = false;
        screen = ENTRY;
        if (autoCry) BattlePanel.cry(species);
    }

    private String typeName(int t) { return Words.TYPES[board.language()][t]; }

    private void list(Canvas c, float bottom) {
        button(c, 14, 12, 314, 56, query.isEmpty() ? word(Words.SEARCH) : "⌕  " + query, false, () -> {
            keyboard = 0;
            screen = SEARCH;
        });
        button(c, 338, 12, 70, 56, favoritesOnly ? "★" : "☆", favoritesOnly, () -> {
            favoritesOnly = !favoritesOnly;
            find();
        });
        button(c, 418, 12, 64, 56, "×", false, () -> search(""));
        if (comparing != 0) {
            button(c, 492, 12, 294, 56, index.entries[comparing].name + "  ×", true, () -> {
                int species = comparing;
                comparing = 0;
                search("");
                show(species);
            });
        } else if (opponent > 0) {
            button(c, 492, 12, 294, 56, word(Words.FOLLOW) + " · " + index.entries[opponent].name, follow, () -> {
                show(opponent);
                follow = true;
            });
        }
        if (index.count == 0) board.label(c, word(Words.NOTHING), 28, 200, 740, 26, DIM);
        float top = 80, end = bottom - 64;
        int rows = Math.max(1, (int) ((end - top) / 94)), size = rows * COLUMNS;
        float step = (end - top) / rows;
        int pages = Math.max(1, (index.count + size - 1) / size);
        page = Math.min(page, pages - 1);
        for (int i = 0; i < size && page * size + i < index.count; i++) {
            int id = index.results[page * size + i];
            float x = 14 + i % COLUMNS * 260, y = top + i / COLUMNS * step, mid = y + (step - 8) / 2;
            button(c, x, y, 252, step - 8, "", false, () -> {
                if (comparing == 0) {
                    show(id);
                } else {
                    selected = id;
                    screen = COMPARE;
                }
            });
            board.picture(c, id, x + 6, mid, 68);
            board.label(c, "#" + DexIndex.number(id), x + 82, mid - 17, 120, 18, GOLD);
            board.label(c, index.entries[id].name, x + 82, mid + 15, 162, 23, TEXT);
            if (favorite[id]) board.label(c, "★", x + 218, mid - 17, 26, 20, GOLD);
        }
        button(c, 14, bottom - 56, 140, 56, "◀", false, () -> page = (page + pages - 1) % pages);
        board.center(c, word(Words.RESULTS) + "  " + index.count + "      " + (page + 1) + " / " + pages,
                     new RectF(164, bottom - 56, 636, bottom), 21, DIM);
        button(c, 646, bottom - 56, 140, 56, "▶", false, () -> page = (page + 1) % pages);
    }

    private void keyboard(Canvas c, float bottom) {
        board.label(c, query.isEmpty() ? word(Words.SEARCH) : query + "_", 20, 42, 430, 27, TEXT);
        button(c, 470, 12, 148, 60, "⌫", false, () -> {
            if (!query.isEmpty()) search(query.substring(0, query.length() - 1));
        });
        button(c, 630, 12, 156, 60, "×", false, () -> search(""));
        float top = 86, step = (bottom - 84 - top) / 4;
        for (int i = 0; i < KEYS && keyboard * KEYS + i < index.keys.length(); i++) {
            String key = String.valueOf(index.keys.charAt(keyboard * KEYS + i));
            button(c, 14 + i % 10 * 78, top + i / 10 * step, 70, step - 8, key, false, () -> {
                if (query.length() < 20) search(query + key);
            });
        }
        int pages = (index.keys.length() + KEYS - 1) / KEYS;
        if (pages > 1) {
            button(c, 14, bottom - 76, 175, 76, (keyboard + 1) + " / " + pages + "  ▶", false,
                   () -> keyboard = (keyboard + 1) % pages);
        }
        button(c, 201, bottom - 76, 585, 76, word(Words.RESULTS) + "  ·  " + index.count + "   →", true, () -> screen = LIST);
    }

    private void bar(Canvas c, float left, float y, float width, float filled, int color) {
        board.bar(c, left, y - 6, width, 12, 0xff303a46);
        if (filled > 0) board.bar(c, left, y - 6, filled, 12, color);
    }

    private void entry(Canvas c, float bottom) {
        DexIndex.Entry mon = index.entries[selected];
        button(c, 14, 12, 134, 54, "← " + word(Words.LIST), false, () -> screen = LIST);
        button(c, 158, 12, 82, 54, "◀", false, () -> show(selected == 1 ? DexIndex.COUNT : selected - 1));
        board.label(c, "#" + DexIndex.number(selected) + "  " + mon.name, 254, 39, 270, 26, TEXT);
        button(c, 536, 12, 82, 54, "▶", false, () -> show(selected % DexIndex.COUNT + 1));
        if (opponent > 0 || follow) {
            button(c, 628, 12, 158, 54, word(Words.FOLLOW), follow, () -> {
                follow = !follow;
                if (follow && opponent > 0) selected = opponent;
            });
        }
        float middle = 80 + (bottom - 80) * .5f; // the stats above, the types that hit it below
        board.surface(c, new RectF(14, 80, 344, middle), false, false);
        button(c, 24, 90, 66, 56, favorite[selected] ? "★" : "☆", favorite[selected], () -> {
            favorite[selected] = !favorite[selected];
            prefs.edit().putBoolean("star" + selected, favorite[selected]).apply();
            int kept = page;
            find();
            page = kept;
        });
        button(c, 268, 90, 66, 56, "♪", false, () -> BattlePanel.cry(selected));
        button(c, 268, 154, 66, 50, "Auto", autoCry, () -> { // (every entry that opens)
            autoCry = !autoCry;
            prefs.edit().putBoolean("cry", autoCry).apply();
            if (autoCry) BattlePanel.cry(selected);
        });
        float size = Math.min(170, middle - 80 - 54);
        board.picture(c, selected, 179 - size / 2, 88 + size / 2, size);
        board.label(c, typeName(mon.type1), 34, middle - 24, 140, 23, board.typeColor(mon.type1));
        if (mon.type2 != mon.type1) board.label(c, typeName(mon.type2), 190, middle - 24, 144, 23, board.typeColor(mon.type2));
        float step = (middle - 80) / 7;
        int total = 0;
        for (int i = 0; i < 6; i++) {
            float y = 80 + (i + .5f) * step;
            board.label(c, statName(i), 366, y, 80, 20, DIM);
            bar(c, 454, y, 264, 264 * mon.stats[i] / 255f, GREEN);
            board.label(c, Integer.toString(mon.stats[i]), 734, y, 52, 21, TEXT);
            total += mon.stats[i];
        }
        board.label(c, word(Words.TOTAL) + "  " + total, 366, 80 + 6.5f * step, 220, 20, GOLD);
        button(c, 600, 80 + 6 * step + 2, 186, step - 2, word(Words.COMPARE), false, () -> {
            comparing = selected;
            favoritesOnly = false;
            search("");
            screen = LIST;
        });
        board.label(c, word(Words.DEFENSE), 16, middle + 22, 500, 20, GOLD);
        cells(c, middle + 42, bottom, (t) -> index.multiplier(t, mon.type1, mon.type2), -1, false);
    }

    private String statName(int i) { return i == 0 ? word(Words.HP) : Words.STATS[board.language()][i - 1]; }

    private void comparison(Canvas c, float bottom) {
        button(c, 14, 12, 202, 54, "← " + word(Words.LIST), false, () -> screen = LIST);
        board.center(c, word(Words.COMPARE), new RectF(226, 12, 574, 66), 24, GOLD);
        button(c, 584, 12, 202, 54, "×", false, () -> {
            int species = selected;
            comparing = 0;
            search("");
            show(species);
        });
        int[] ids = { comparing, selected };
        for (int side = 0; side < 2; side++) {
            DexIndex.Entry mon = index.entries[ids[side]];
            float x = 14 + side * 410;
            board.surface(c, new RectF(x, 80, x + 362, 200), false, false);
            board.picture(c, ids[side], x + 6, 140, 96);
            board.label(c, mon.name, x + 110, 118, 244, 25, TEXT);
            String types = typeName(mon.type1) + (mon.type1 == mon.type2 ? "" : " / " + typeName(mon.type2));
            board.label(c, types, x + 110, 160, 244, 19, board.typeColor(mon.type1));
        }
        float step = (bottom - 210) / 6;
        for (int i = 0; i < 6; i++) {
            int a = index.entries[comparing].stats[i], b = index.entries[selected].stats[i];
            float y = 210 + (i + .5f) * step;
            board.center(c, statName(i), new RectF(346, y - 20, 454, y + 20), 21, GOLD);
            board.label(c, Integer.toString(a), 19, y, 56, 23, a > b ? GREEN : TEXT);
            board.label(c, Integer.toString(b), 734, y, 52, 23, b > a ? GREEN : TEXT);
            bar(c, 79, y, 255, 0, 0);
            board.bar(c, 334 - a, y - 6, a, 12, a > b ? GREEN : DIM); // (both grow away from the middle)
            bar(c, 464, y, 255, b, b > a ? GREEN : DIM);
        }
    }

    private interface Matchup { int of(int type); }

    // One cell for each type, with its multiplier
    private void cells(Canvas c, float top, float bottom, Matchup matchup, int active, boolean buttons) {
        int columns = 6, rows = (index.types + columns - 1) / columns;
        float w = 772f / columns, h = (bottom - top) / rows, line = Math.min(20, h * .19f);
        for (int i = 0; i < index.types; i++) {
            int t = i, tenths = matchup.of(i);
            float x = 14 + i % columns * w, y = top + i / columns * h, mid = y + (h - 7) / 2;
            if (buttons) button(c, x, y, w - 7, h - 7, "", t == active, () -> type = t);
            else board.surface(c, new RectF(x, y, x + w - 7, y + h - 7), false, false);
            board.label(c, typeName(i), x + 8, mid - line, w - 23, line * 1.36f, board.typeColor(i));
            board.label(c, PanelOptions.matchup(tenths), x + 8, mid + line, w - 23, line * 1.5f, BattlePanel.Board.matchupColor(tenths));
        }
    }

    private void chart(Canvas c, float bottom) {
        board.label(c, defense ? "VS  →  " + typeName(type) : typeName(type) + "  →  VS", 20, 41, 340, 28, board.typeColor(type));
        button(c, 378, 12, 194, 58, word(Words.ATTACK), !defense, () -> defense = false);
        button(c, 582, 12, 204, 58, word(Words.DEFENSE), defense, () -> defense = true);
        cells(c, 88, bottom, (t) -> defense ? index.multiplier(t, type, type) : index.multiplier(type, t, t), type, true);
    }
}
