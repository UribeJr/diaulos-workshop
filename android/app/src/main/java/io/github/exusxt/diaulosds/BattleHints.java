package io.github.exusxt.diaulosds;

import org.json.JSONArray;

// The optional advice during a battle: which move to use now, or whom to send in. It reads the battle as it stands
// (Ds::Fight in rated.h), works it out in the background and keeps the result until something changes.
final class BattleHints {
    static final int GOES_ON = 5; // DS_LOCK_BIDE in panel.h: from here on the game waits although no move can be chosen

    private static final int OUT = 1024, SEEN = 2048; // DS_F_* in panel.h
    // hu_status to Duel's
    private static final int[] STATUS = { 0, Duel.ASLEEP, Duel.POISONED, Duel.TOXIC_POISON, Duel.PARALYZED, Duel.FROZEN, Duel.BURNED };

    private final BattlePanel.Board board;
    private String key = "";
    private Thread worker;
    private BattleAdvice.Advice advice;

    BattleHints(BattlePanel.Board board) { this.board = board; }

    void clear() {
        if (worker != null) worker.interrupt();
        worker = null;
        advice = null;
        key = "";
    }

    // Once per published change. The result follows a moment later.
    void update(JSONArray fight, DexIndex index) {
        String now = fight == null || fight.length() == 0 || index == null ? "" : fight.toString();
        if (now.equals(key)) return;
        clear();
        key = now;
        if (now.isEmpty()) return;
        Duel.Position p = read(fight);
        if (p == null) return;
        worker = new Thread(() -> {
            BattleAdvice.Advice found;
            try {
                Duel duel = new Duel(index);
                duel.position(p);
                found = BattleAdvice.find(duel, duel.options(), Duel.SWITCH);
            } catch (java.util.concurrent.CancellationException stale) {
                return;
            }
            board.post(() -> {
                if (!now.equals(key)) return;
                advice = found;
                board.invalidate();
            });
        }, "ds-advice");
        worker.setPriority(Thread.NORM_PRIORITY - 1); // (the game goes first)
        worker.start();
    }

    private static Duel.Position read(JSONArray fight) {
        Duel.Position p = new Duel.Position();
        JSONArray own = fight.optJSONArray(0), foes = fight.optJSONArray(1);
        p.active = p.foeActive = -1;
        p.own = new Duel.Now[own.length()];
        for (int i = 0; i < p.own.length; i++) {
            p.own[i] = fighter(own.optJSONArray(i), true);
            if ((flags(own.optJSONArray(i)) & OUT) != 0) p.active = i;
        }
        Duel.Now[] seen = new Duel.Now[foes.length()];
        Duel.Fighter[] hidden = new Duel.Fighter[foes.length()];
        int n = 0, m = 0;
        for (int i = 0; i < foes.length(); i++) {
            Duel.Now foe = fighter(foes.optJSONArray(i), false);
            int flags = flags(foes.optJSONArray(i));
            if ((flags & SEEN) == 0) {
                hidden[m++] = foe.f;
                continue;
            }
            if ((flags & OUT) != 0) p.foeActive = n;
            seen[n++] = foe;
        }
        p.foe = java.util.Arrays.copyOf(seen, n);
        p.hidden = java.util.Arrays.copyOf(hidden, m);
        p.replacing = fight.optInt(2) != 0;
        p.passing = fight.optInt(3) != 0;
        p.held = fight.optInt(4) != 0;
        p.weather = fight.optInt(5);
        p.weatherFor = fight.optInt(6);
        p.hiddenCount = fight.optInt(7);
        for (int s = 0; s < 2; s++) {
            JSONArray side = fight.optJSONArray(8 + s);
            p.reflect[s] = side.optInt(0);
            p.screen[s] = side.optInt(1);
            p.safeguard[s] = side.optInt(2);
            p.spikes[s] = side.optInt(3) != 0;
            p.future[s] = side.optInt(4);
            p.futureDamage[s] = side.optInt(5);
        }
        return p.active >= 0 && p.foeActive >= 0 && (p.replacing || p.foe[p.foeActive].hp > 0) ? p : null;
    }

    private static int flags(JSONArray a) { return a.optInt(17); }

    private static Duel.Now fighter(JSONArray a, boolean own) {
        Duel.Now now = new Duel.Now();
        Duel.Fighter f = now.f = new Duel.Fighter();
        JSONArray rated = a.optJSONArray(0), stats = rated.optJSONArray(3), rows = rated.optJSONArray(4);
        f.species = rated.optInt(0);
        f.level = rated.optInt(1);
        f.item = rated.optInt(2);
        f.type1 = a.optJSONArray(1).optInt(0);
        f.type2 = a.optJSONArray(1).optInt(1);
        for (int k = 0; k < 6; k++) f.stats[k] = Math.max(1, stats.optInt(k));
        int n = rows.length();
        while (n > 0 && rows.optJSONArray(n - 1).optInt(Duel.NUMBER) == 0) n--;
        f.moves = new int[n][Duel.COLUMNS]; // (an empty place in between stays one: the options are places)
        if (own) now.pp = new int[n];
        for (int k = 0; k < n; k++) {
            for (int c = 0; c < Duel.COLUMNS; c++) f.moves[k][c] = rows.optJSONArray(k).optInt(c);
            if (own) now.pp[k] = a.optJSONArray(6).optInt(k);
        }
        now.hp = Math.min(a.optInt(2), f.stats[0]);
        int status = a.optInt(3), flags = flags(a);
        now.status = status > 0 && status < STATUS.length ? STATUS[status] : 0;
        now.poison = a.optInt(4);
        now.substitute = a.optInt(5);
        for (int k = 0; k < 7; k++) now.stages[k + 1] = a.optJSONArray(7).optInt(k);
        now.last = place(a, 8, n);
        now.disabled = place(a, 9, n);
        now.encored = place(a, 10, n);
        int charging = place(a, 11, n), locked = place(a, 12, n);
        if (charging >= 0) now.charging = f.moves[charging];
        if (locked >= 0) now.locked = f.moves[locked];
        now.count = a.optInt(13);
        now.protects = a.optInt(14);
        now.perish = a.optInt(15);
        now.gender = a.optInt(16);
        now.confused = (flags & 1) != 0;
        now.seeded = (flags & 2) != 0;
        now.recharging = (flags & 4) != 0;
        now.cursed = (flags & 8) != 0;
        now.nightmare = (flags & 16) != 0;
        now.inLove = (flags & 32) != 0;
        now.focused = (flags & 64) != 0;
        now.curled = (flags & 128) != 0;
        now.aimedAt = (flags & 256) != 0;
        now.trapped = (flags & 512) != 0;
        return now;
    }

    private static int place(JSONArray a, int field, int moves) {
        int k = a.optInt(field) - 1;
        return k < moves ? k : -1;
    }

    // The place of the best move, -1 for none or when it makes no difference (frozen)
    int move() {
        if (advice == null || advice.move < 0) return -1;
        double low = 1, high = 0;
        int moves = 0;
        for (int i = 0; i < advice.options.length && advice.options[i] < Duel.SWITCH; i++) {
            low = Math.min(low, advice.values[i]);
            high = Math.max(high, advice.values[i]);
            moves++;
        }
        return moves > 1 && low == high ? -1 : advice.options[advice.move];
    }

    // The team row to send in, -1 when staying is better
    int change() { return advice == null || advice.best < 0 || advice.options[advice.best] < Duel.SWITCH ? -1 : advice.options[advice.best] - Duel.SWITCH; }
}
