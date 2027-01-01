package io.github.exusxt.diaulosds;

import android.graphics.Canvas;
import android.graphics.RectF;
import org.json.JSONArray;

// The optional team helper on the battle order screen. The own cards keep the plain page's actions; a touched opponent
// shows how each own Pokémon does against it.
final class TeamPanel {
    static final int FOE = 40; // touch codes 40 to 45, never sent to the game
    static final int TOP = 100;
    private static final int TEXT = BattlePanel.Board.TEXT, DIM = BattlePanel.Board.DIM, GOLD = BattlePanel.Board.GOLD,
        GREEN = 0xff54d68a, WARN = 0xffff9269;

    private final BattlePanel.Board board;
    private JSONArray source, own, foes;
    private String foeKey = "";
    private int selected = -1, stars, first; // stars: a bit for each suggested one; first: the one to begin with
    private String suggested = "";
    private TeamHelper.Matchup[][] table;

    TeamPanel(BattlePanel.Board board) { this.board = board; }

    void tap(int code) { selected = selected == code - FOE ? -1 : code - FOE; }

    private static boolean known(int species) { return species >= 1 && species <= DexIndex.COUNT; }

    // Works the matchups out once for each published change. false: nothing to help with, the plain page is drawn
    boolean load(JSONArray data, JSONArray helper, JSONArray team, DexIndex index) {
        if (source == data) return table != null;
        source = data;
        table = null;
        if (index == null || helper == null || helper.length() < 6) return false;
        own = helper.optJSONArray(2);
        foes = helper.optJSONArray(3);
        int n = team.length(), m = foes.length();
        if (n == 0 || n > 6 || m == 0 || m > 6 || own.length() != n) return false;
        for (int i = 0; i < n; i++) if (!known(species(team, i))) return false;
        for (int f = 0; f < m; f++) if (!known(foes.optJSONArray(f).optInt(1))) return false;
        String key = foes.toString();
        if (!key.equals(foeKey)) {
            foeKey = key;
            selected = -1;
        }
        TeamHelper.Matchup[][] result = new TeamHelper.Matchup[n][m];
        for (int i = 0; i < n; i++) {
            DexIndex.Entry mon = index.entries[species(team, i)];
            JSONArray attacks = own.optJSONArray(i);
            int[] moves = new int[attacks.length()];
            for (int k = 0; k < moves.length; k++) moves[k] = attacks.optJSONArray(k).optInt(1);
            for (int f = 0; f < m; f++) {
                DexIndex.Entry foe = index.entries[foes.optJSONArray(f).optInt(1)];
                result[i][f] = TeamHelper.rate(index, moves, mon.type1, mon.type2, foe.type1, foe.type2);
            }
        }
        table = result;
        suggest(helper, index);
        return true;
    }

    // The three that win most often against what the computer may bring, and which of them should begin (Duel)
    private void suggest(JSONArray helper, DexIndex index) {
        JSONArray mine = helper.optJSONArray(4), theirs = helper.optJSONArray(5);
        final String key = helper.optInt(0) + "/" + helper.optInt(1) + mine + theirs;
        if (key.equals(suggested)) return;
        suggested = key;
        stars = 0;
        if (helper.optInt(0) != 3 || mine.length() < 3 || theirs.length() < 3) return;
        final int limit = helper.optInt(1);
        try {
            final Duel.Fighter[] us = TeamPick.fighters(mine, index), them = TeamPick.fighters(theirs, index);
            new Thread(() -> {
                Duel duel = new Duel(index);
                duel.seed(1);
                int[] three = duel.pick(us, them, limit, 60, null);
                board.post(() -> {
                    if (three == null || !key.equals(suggested)) return;
                    first = three[0];
                    stars = 1 << three[0] | 1 << three[1] | 1 << three[2];
                    board.invalidate();
                });
            }, "ds-three").start();
        } catch (org.json.JSONException | RuntimeException invalid) {
            android.util.Log.e("DiaulosDS", "Suggested three", invalid);
        }
    }

    private static int species(JSONArray team, int i) { return team.optJSONArray(i).optInt(BattlePanel.Field.SPECIES); }

    private String[] words() { return Words.HELPER[board.language()]; }
    private String type(int t) { return Words.TYPES[board.language()][t]; }

    private void types(Canvas c, DexIndex.Entry mon, float x, float y, float w, float size, boolean center) {
        boolean two = mon.type1 != mon.type2;
        String first = type(mon.type1), second = two ? type(mon.type2) : "", slash = two ? " / " : "";
        float width = board.measure(first + slash + second, size);
        if (width > w) {
            size *= w / width;
            width = w;
        }
        if (center) x += (w - width) / 2;
        x += board.label(c, first, x, y, w, size, BattlePanel.Board.typeColor(mon.type1));
        if (!two) return;
        x += board.label(c, slash, x, y, w, size, DIM);
        board.label(c, second, x, y, w, size, BattlePanel.Board.typeColor(mon.type2));
    }

    // Left of the L button: the legend, or the touched opponent's weaknesses
    void header(Canvas c, DexIndex index) {
        String[] words = words();
        if (selected < 0) {
            float width = board.label(c, "DIAULOS", 24, 50, 150, 24, TEXT);
            board.label(c, "DS", 24 + width + 8, 50, 50, 24, GOLD);
            if (stars != 0) board.label(c, "★ " + words[0], 226, 50, 140, 20, GOLD);
            board.label(c, "▲ " + words[1], 384, 50, 105, 20, GREEN);
            board.label(c, "▼ " + words[2], 504, 50, 110, 20, WARN);
            return;
        }
        JSONArray foe = foes.optJSONArray(selected);
        DexIndex.Entry entry = index.entries[foe.optInt(1)];
        float x = 24 + board.label(c, foe.optString(0), 24, 30, 260, 24, TEXT) + 16;
        board.label(c, words[3], x, 30, 610 - x, 19, DIM);
        float total = 0;
        for (int t = 0; t < index.types; t++) {
            int tenths = index.multiplier(t, entry.type1, entry.type2);
            if (tenths > 10) total += board.measure(type(t) + " " + PanelOptions.matchup(tenths), 20) + 14;
        }
        float scale = Math.min(1, 586 / Math.max(1, total)); // (seven weaknesses share the line)
        x = 24;
        for (int t = 0; t < index.types; t++) {
            int tenths = index.multiplier(t, entry.type1, entry.type2);
            if (tenths <= 10) continue;
            x += board.label(c, type(t) + " " + PanelOptions.matchup(tenths), x, 66, 586, 20 * scale,
                             BattlePanel.Board.typeColor(t)) + 14 * scale;
        }
    }

    void draw(Canvas c, JSONArray team, DexIndex index, float height) {
        for (int f = 0; f < foes.length(); f++) {
            JSONArray foe = foes.optJSONArray(f);
            float x = 16 + f * 129.2f;
            RectF cell = new RectF(x, TOP, x + 122, TOP + 112);
            board.box(c, cell, FOE + f, false);
            if (f == selected) board.ring(c, cell, GOLD);
            board.picture(c, foe.optInt(1), x + 34, TOP + 29, 54);
            board.center(c, foe.optString(0), new RectF(x, TOP + 58, x + 122, TOP + 82), 18, TEXT);
            types(c, index.entries[foe.optInt(1)], x + 5, TOP + 96, 112, 16, true);
        }
        float top = TOP + 122, h = (height - top - 6) / 3;
        for (int i = 0; i < team.length(); i++) {
            JSONArray card = team.optJSONArray(i);
            float x = 16 + i % 2 * 389, y = top + i / 2 * h, end = y + h - 10, line = (end - y) / 4;
            int order = card.optInt(BattlePanel.Field.ORDER), species = species(team, i);
            board.box(c, new RectF(x, y, x + 379, end), card.optInt(BattlePanel.Field.ACTION), order > 0);
            float size = Math.min(76, line * 2.4f);
            board.picture(c, species, x + 8, y + line * 1.5f, size);
            board.label(c, card.optString(BattlePanel.Field.NAME), x + 94, y + line * .8f, 182, 24, TEXT);
            if ((stars & 1 << i) != 0) board.label(c, i == first ? "★1" : "★", x + 280, y + line * .8f, 44, 24, GOLD);
            board.label(c, BattlePanel.Board.PICK_KEYS[i], x + 326, y + line * .8f, 44, 22, GOLD);
            types(c, index.entries[species], x + 94, y + line * 1.8f, 215, 18, false);
            if (order > 0) board.badge(c, order, x + 345, y + line * 1.85f, 17);
            if (selected < 0) overview(c, table[i], x + 94, y + line * 3);
            else matchup(c, own.optJSONArray(i), table[i][selected], x, y + line * 3);
        }
    }

    // The opponents this Pokémon is strong and weak against
    private void overview(Canvas c, TeamHelper.Matchup[] row, float x, float y) {
        for (int verdict = 1; verdict >= -1; verdict -= 2) {
            boolean any = false;
            for (int f = 0; f < row.length; f++) {
                if (row[f].verdict != verdict) continue;
                if (!any) x += board.label(c, verdict > 0 ? "▲" : "▼", x, y, 30, 19, verdict > 0 ? GREEN : WARN) + 5;
                any = true;
                board.picture(c, foes.optJSONArray(f).optInt(1), x, y, 34);
                x += 36;
            }
            if (any) x += 10;
        }
    }

    // The best move against the touched opponent, and what its own types do
    private void matchup(Canvas c, JSONArray attacks, TeamHelper.Matchup m, float x, float y) {
        float left = x + 94;
        if (m.move >= 0) {
            JSONArray move = attacks.optJSONArray(m.move);
            left += board.label(c, move.optString(0), left, y, 126, 19, BattlePanel.Board.typeColor(move.optInt(1))) + 8;
            board.label(c, PanelOptions.matchup(m.attack), left, y, 34, 22, BattlePanel.Board.matchupColor(m.attack));
        } else {
            board.label(c, "—", left, y, 34, 22, DIM);
        }
        board.label(c, words()[4], x + 266, y, 50, 17, DIM);
        board.label(c, PanelOptions.matchup(m.defense), x + 320, y, 30, 22, m.defense > 10 ? WARN : m.defense < 10 ? GREEN : DIM);
        if (m.verdict != 0) board.label(c, m.verdict > 0 ? "▲" : "▼", x + 353, y, 22, 19, m.verdict > 0 ? GREEN : WARN);
    }

    // ---- switch after a KO ----

    private static int active(JSONArray team) {
        for (int i = 0; i < team.length(); i++) {
            if (team.optJSONArray(i).optBoolean(BattlePanel.Field.ACTIVE)) return i;
        }
        return -1;
    }

    // The recommended team row, -1 without advice
    static int advised(JSONArray ko, JSONArray team) {
        JSONArray advice = ko.optJSONArray(BattlePanel.Field.KO_ADVICE);
        if (advice == null || advice.length() == 0 || advice.length() != team.length() || active(team) < 0) return -1;
        return advise(advice, team, ko.optBoolean(BattlePanel.Field.KO_RAISED));
    }

    private static int advise(JSONArray advice, JSONArray team, boolean raised) {
        int n = team.length();
        int[] attack = new int[n], defense = new int[n], hp = new int[n], max = new int[n], status = new int[n];
        for (int i = 0; i < n; i++) {
            JSONArray card = team.optJSONArray(i);
            attack[i] = Math.max(0, advice.optJSONArray(i).optInt(0));
            defense[i] = advice.optJSONArray(i).optInt(1);
            hp[i] = card.optInt(BattlePanel.Field.HP);
            max[i] = card.optInt(BattlePanel.Field.MAX);
            status[i] = card.optInt(BattlePanel.Field.STATUS);
        }
        return TeamHelper.advise(attack, defense, hp, max, status, active(team), raised);
    }

    // The recommendation and what speaks for it, in the box b
    void advice(Canvas c, JSONArray ko, JSONArray team, int row, RectF b) {
        int language = board.language(), active = active(team);
        JSONArray advice = ko.optJSONArray(BattlePanel.Field.KO_ADVICE), card = team.optJSONArray(active);
        float x = b.left + 18, w = b.width() - 36, line = b.height() / 3, y = b.top + line * .62f;
        boolean raised = ko.optBoolean(BattlePanel.Field.KO_RAISED);
        board.box(c, b, 0, false);
        board.label(c, "★ " + (row == active ? Words.STAY[language]
                                             : Words.CHANGE[language] + ": " + team.optJSONArray(row).optString(0)), x, y, w, 23, GOLD);
        numbers(c, advice.optJSONArray(row), x, y += line * .92f, b.right);
        y += line * .92f;
        if (row == active) {
            boolean stats = raised && advise(advice, team, false) != active;
            board.label(c, Words.REASONS[language][stats ? 3 : 4], x, y, w, 18, DIM);
            return;
        }
        int condition = TeamHelper.condition(card.optInt(BattlePanel.Field.HP), card.optInt(BattlePanel.Field.MAX),
                                             card.optInt(BattlePanel.Field.STATUS));
        float left = x + board.label(c, card.optString(0), x, y, 150, 18, DIM) + 12;
        if (condition != TeamHelper.FINE) {
            board.label(c, Words.REASONS[language][condition - 1], left, y, b.right - 18 - left, 18, WARN);
            return;
        }
        JSONArray mine = advice.optJSONArray(active);
        board.label(c, mine.optInt(0) < 0 ? "—" : PanelOptions.matchup(mine.optInt(0)), left, y, 40, 18, DIM);
        takes(c, mine.optInt(1), y, b.right, 18);
    }

    private void numbers(Canvas c, JSONArray a, float x, float y, float right) {
        int attack = a.optInt(0);
        if (attack < 0) {
            board.label(c, "—", x, y, 40, 20, DIM);
        } else {
            x += board.label(c, a.optString(2), x, y, 170, 20, BattlePanel.Board.typeColor(a.optInt(3))) + 8;
            board.label(c, PanelOptions.matchup(attack), x, y, 40, 21, BattlePanel.Board.matchupColor(attack));
        }
        takes(c, a.optInt(1), y, right, 21);
    }

    private void takes(Canvas c, int defense, float y, float right, float size) {
        board.label(c, words()[4], right - 116, y, 58, 17, DIM);
        board.label(c, PanelOptions.matchup(defense), right - 52, y, 40, size, defense > 10 ? WARN : defense < 10 ? GREEN : DIM);
    }
}
