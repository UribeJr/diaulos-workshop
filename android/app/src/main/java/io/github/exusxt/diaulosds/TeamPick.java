package io.github.exusxt.diaulosds;

import android.graphics.Canvas;
import android.graphics.RectF;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import org.json.JSONArray;
import org.json.JSONException;

// Picking or registering the six by touch, with a recommendation for the cup (team_link.cpp, team_entry.c).
final class TeamPick {
    private static native int[] state();
    private static native byte[] pool();
    private static native void send(int pool, int action, int[] values);
    private static native boolean loadWorkshop(int pool, int[] values);
    private static native int workshopResult();

    private static final int READY = 1, LEVELS = 3; // DS_TEAM_* in panel.h
    private static final int ADD = 1, REMOVE = 2, ENTER = 3, TAKE = 4, BUTTON = 5;
    private static final int KEY_B = 0, KEY_A = 1, KEY_UP = 2, KEY_DOWN = 3;
    private static final int EMPTY = -1; // an entry of the state; below that: a Pokémon that is not in the pool
    private static final int TEXT = BattlePanel.Board.TEXT, DIM = BattlePanel.Board.DIM, GOLD = BattlePanel.Board.GOLD,
        GREEN = 0xff54d68a, WARN = 0xffff9269;
    private static final int ALL = 0, RENTED = 2, CREATED = 3; // the filters; 1 is the own Pokémon only
    private static final int PAGE = 12;

    private static final class Entry {
        Duel.Fighter mon;
        String name;
        int source;
    }

    private interface Builder { TeamBuilder.Team build(boolean[] allowed); }

    private static final class Advice { // of one filter; done without a team: there is none
        TeamBuilder.Team team;
        boolean done;
    }

    private final BattlePanel.Board board;
    private int[] state;
    private int loaded;
    private Entry[] entries = new Entry[0];
    private String[] moveNames, itemNames;
    private String title = "", room = "";
    private int rentals, round, low, high, cap, unique, registering, trainers;
    private int source, page, filter;
    private boolean suggesting, advising, creating; // advising: gDS.Advice, creating: gDS.Create
    private Advice[] advice = new Advice[4];
    private boolean[][] tired = new boolean[4][]; // species left out of the next suggestions
    private Builder builder;
    private final ArrayList<RectF> places = new ArrayList<>();
    private final ArrayList<Runnable> actions = new ArrayList<>();
    private int pressed = -1;
    private DexIndex workshopDex;
    private boolean workshopPending;

    TeamPick(BattlePanel.Board board) { this.board = board; }

    boolean active() { return state != null && loaded == state[0]; }

    // True when something changed
    boolean poll(DexIndex index) {
        int[] next = state();
        if (workshopPending) {
            int result=workshopResult();
            if(result!=0 || next==null){
                workshopPending=false;
                if(result>0) {
                    if(next!=null && next[0]!=loaded && load(index)) loaded=next[0];
                    state=next;
                    show(rentals+2);
                    int[] selection=new int[6]; Arrays.fill(selection,-1); int at=0;
                    for(int i=0;i<entries.length && at<6;i++) if(entries[i].source==rentals+2)selection[at++]=i;
                    if(at==result) send(TAKE,selection);
                    return true;
                }
                int slot=(-result)%100;
                String why=result==-2?"Clear the selected party before importing":result<=-400?"Duplicate species or held item in slot "+slot:
                    result<=-300?"Illegal move in slot "+slot:result<=-200?"Held item not allowed in slot "+slot:
                    result<=-100?"Species or level is not allowed in slot "+slot:"Team entry closed or empty";
                android.widget.Toast.makeText(board.getContext(),why,android.widget.Toast.LENGTH_LONG).show();
            }
        }
        if (Arrays.equals(next, state)) return false;
        if (next != null && next[0] != loaded) {
            if (load(index)) loaded = next[0];
            else next = null;
        }
        cancel();
        state = next;
        return true;
    }

    private boolean load(DexIndex index) {
        workshopDex=index;
        entries = new Entry[0];
        builder = null;
        advice = new Advice[4];
        tired = new boolean[4][];
        try {
            JSONArray root = new JSONArray(new String(pool(), StandardCharsets.UTF_8));
            JSONArray mons = root.getJSONArray(0), cup = root.getJSONArray(1), moves = root.getJSONArray(2);
            rentals = root.getInt(3);
            title = root.getString(4).replace('\n', ' ').trim();
            room = root.getString(5).replace('\n', ' ').trim();
            round = root.getInt(6);
            low = root.getInt(7);
            high = root.getInt(8);
            cap = root.getInt(9);
            unique = root.getInt(10);
            registering = root.getInt(11);
            boolean castle = root.getInt(12) != 0;
            advising = root.getInt(13) != 0;
            creating = root.getInt(14) != 0;
            moveNames = new String[moves.length()];
            for (int i = 0; i < moveNames.length; i++) moveNames[i] = moves.getString(i);
            JSONArray items=root.getJSONArray(15);itemNames=new String[items.length()];for(int i=0;i<items.length();i++)itemNames[i]=items.getString(i);
            Entry[] list = new Entry[mons.length()];
            Duel.Fighter[] candidates = new Duel.Fighter[list.length];
            for (int i = 0; i < list.length; i++) {
                JSONArray m = mons.getJSONArray(i);
                Entry e = list[i] = new Entry();
                candidates[i] = e.mon = fighter(m.getJSONArray(2), index);
                e.name = m.getString(0).trim();
                if (e.name.isEmpty()) e.name = index.entries[e.mon.species].name;
                e.source = m.getInt(1);
            }
            Duel.Fighter[][] foes = new Duel.Fighter[cup.length()][];
            for (int t = 0; t < foes.length; t++) foes[t] = fighters(cup.getJSONArray(t), index);
            entries = list;
            trainers = foes.length;
            source = rentals;
            for (Entry e : list) source = Math.min(source, e.source);
            page = 0;
            filter = ALL;
            suggesting = trainers > 0;
            if (trainers > 0) suggest(index, candidates, foes, castle);
            return true;
        } catch (JSONException | RuntimeException invalid) {
            android.util.Log.e("DiaulosDS", "Team entry", invalid);
            return false;
        }
    }

    static Duel.Fighter[] fighters(JSONArray list, DexIndex index) throws JSONException {
        Duel.Fighter[] out = new Duel.Fighter[list.length()];
        for (int i = 0; i < out.length; i++) out[i] = fighter(list.getJSONArray(i), index);
        return out;
    }

    // [species, level, item, stats, moves] (rated.h)
    private static Duel.Fighter fighter(JSONArray from, DexIndex index) throws JSONException {
        Duel.Fighter f = new Duel.Fighter();
        f.species = from.getInt(0);
        f.level = from.getInt(1);
        f.item = from.getInt(2);
        f.type1 = index.entries[f.species].type1;
        f.type2 = index.entries[f.species].type2;
        for (int k = 0; k < 6; k++) f.stats[k] = from.getJSONArray(3).getInt(k);
        JSONArray moves = from.getJSONArray(4);
        f.moves = new int[moves.length()][Duel.COLUMNS];
        for (int m = 0; m < f.moves.length; m++) {
            for (int k = 0; k < Duel.COLUMNS; k++) f.moves[m][k] = moves.getJSONArray(m).getInt(k);
        }
        return f;
    }

    // The calculation takes a moment, longer with full boxes, so it stays off the drawing thread.
    private void suggest(DexIndex index, Duel.Fighter[] candidates, Duel.Fighter[][] foes, boolean castle) {
        final Advice[] mine = advice;
        final int limit = cap;
        mine[ALL] = new Advice();
        new Thread(() -> {
            Builder made = castle ? new TeamBuilder.Castle(index, candidates, foes)::build
                                  : new TeamBuilder(index, candidates, foes, limit)::build;
            board.post(() -> {
                if (advice != mine) return; // another screen by now
                builder = made;
                compute(ALL);
                if (filter != ALL) compute(filter);
            });
        }, "ds-team").start();
    }

    private void compute(int which) {
        final Advice result = advice[which] = new Advice();
        final Builder with = builder;
        if (with == null) return;
        final Advice[] mine = advice;
        final boolean[] allowed = new boolean[entries.length];
        for (int i = 0; i < allowed.length; i++) {
            int from = entries[i].source, kind = from == rentals ? RENTED : from == rentals+1 ? CREATED : 1;
            allowed[i] = (which == ALL || which == kind) &&
                (tired[which] == null || !tired[which][entries[i].mon.species]);
        }
        new Thread(() -> {
            TeamBuilder.Team team;
            synchronized (with) { // (one at a time, it keeps what it has worked out)
                team = with.build(allowed);
            }
            board.post(() -> {
                if (advice != mine || mine[which] != result) return;
                if (team == null && tired[which] != null) { // nothing left: start over
                    tired[which] = null;
                    compute(which);
                    return;
                }
                result.team = team;
                result.done = true;
                board.invalidate();
            });
        }, "ds-team").start();
    }

    // Another proposal does without the three that the current one relies on most.
    private void another() {
        Advice a = advice[filter];
        if (a == null || a.team == null) return;
        if (tired[filter] == null) tired[filter] = new boolean[DexIndex.COUNT + 1];
        for (int i = 0; i < 3; i++) tired[filter][entries[a.team.members[i]].mon.species] = true;
        compute(filter);
    }

    // ---- touch ----

    private int hit(float x, float y) {
        for (int i = 0; i < places.size(); i++) if (places.get(i).contains(x, y)) return i;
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

    private void send(int action, int... values) { if (state != null) send(state[0], action, values); }

    // ---- drawing ----

    private RectF area(Canvas c, float x, float y, float w, float h, boolean active, Runnable action) {
        RectF b = new RectF(x, y, x + w, y + h);
        boolean down = false;
        if (action != null) {
            down = places.size() == pressed;
            places.add(b);
            actions.add(action);
        }
        board.surface(c, b, active, down);
        return b;
    }

    // Without an action it is drawn, but dim.
    private void button(Canvas c, float x, float y, float w, float h, String s, boolean active, int color, Runnable action) {
        RectF b = area(c, x, y, w, h, active, action);
        board.center(c, s, b, 20, action == null && !active ? DIM : active ? GREEN : color);
    }

    private void center(Canvas c, String s, float x, float y, float w, float size, int color) {
        board.center(c, s, new RectF(x - w / 2, y - size, x + w / 2, y + size), size, color);
    }

    private void types(Canvas c, Duel.Fighter m, float x, float y, float w) {
        String[] names = Words.TYPES[board.language()];
        String a = names[m.type1], b = m.type1 == m.type2 ? "" : names[m.type2], slash = b.isEmpty() ? "" : " / ";
        float size = Math.min(17, 17 * w / Math.max(1, board.measure(a + slash + b, 17)));
        x += board.label(c, a, x, y, w, size, BattlePanel.Board.typeColor(m.type1));
        x += board.label(c, slash, x, y, w, size, DIM);
        board.label(c, b, x, y, w, size, BattlePanel.Board.typeColor(m.type2));
    }

    private int picked() {
        int n = 0;
        for (int i = 3; i < 9; i++) if (state[i] != EMPTY) n++;
        return n;
    }

    private int slot(int entry) {
        for (int i = 8; i >= 3; i--) if (state[i] == entry) return i - 3;
        return -1;
    }

    // Not to be picked now: it is in the team, or another one of its species is.
    private boolean blocked(int entry) {
        if (unique < 0) return false;
        if (slot(entry) >= 0) return true;
        for (int i = 3; i < 9 && unique == 1; i++) {
            if (state[i] >= 0 && entries[state[i]].mon.species == entries[entry].mon.species) return true;
        }
        return false;
    }

    private boolean has(int wanted) {
        for (Entry e : entries) if (e.source == wanted) return true;
        return false;
    }

    private boolean inBox() { return !suggesting && source > 0 && source < rentals; }

    private int nextBox() { // the next one with usable Pokémon, 0 for none
        int from = inBox() ? source : 0;
        for (int k = 1; k < rentals; k++) {
            int box = (from + k - 1) % (rentals - 1) + 1;
            if (has(box)) return box;
        }
        return 0;
    }

    void openWorkshop() {
        if(!active() || workshopDex==null || moveNames==null) return;
        final int cupGeneration=loaded;
        int[][] defaults=new int[252][];
        for(Entry e:entries) {
            if(e.source<rentals || e.source>rentals+1)continue;
            int[] m=new int[4];
            for(int i=0;i<Math.min(4,e.mon.moves.length);i++)m[i]=e.mon.moves[i][Duel.NUMBER];
            defaults[e.mon.species]=m;
        }
        try {
        WorkshopCatalog catalog=new WorkshopCatalog(board.activity);
        new Workshop(board.activity,workshopDex,moveNames,itemNames,defaults,low,high,unique,cap,team->{
            if(!active()||loaded!=cupGeneration||picked()!=0||!loadWorkshop(cupGeneration,team)){
                android.widget.Toast.makeText(board.getContext(),"Clear your current team and try again at team selection",android.widget.Toast.LENGTH_LONG).show();
                return;
            }
            workshopPending=true;
        },catalog,null).open();
        }catch(Exception e){android.widget.Toast.makeText(board.activity,"Could not open Workshop catalog",android.widget.Toast.LENGTH_LONG).show();android.util.Log.e("DiaulosWorkshop","Live catalog",e);}
    }
    private void show(int next) {
        suggesting = false;
        source = next;
        page = 0;
    }

    // height: what the page has, without the tabs
    void draw(Canvas c, float height) {
        places.clear();
        actions.clear();
        String[] w = Words.PICK[board.language()];
        float x = 16 + board.label(c, title, 16, 30, 230, 24, TEXT) + 12;
        x += board.label(c, room + (round != 0 ? "  " + w[24] : ""), x, 30, 200, 20, GOLD) + 14;
        String rules = "Lv. " + (low == high ? "" + low : low + "–" + high) + (cap > 0 ? "    " + w[18] + " " + cap : "");
        board.label(c, rules, x, 30, Math.max(60, (registering != 0 ? 650 : 784) - x), 18, DIM);
        if (registering != 0) board.right(c, w[23], 784, 30, 130, 19, GREEN);
        float bottom = height - 8;
        if (state[1] > READY) {
            question(c, w, bottom);
            return;
        }
        int box = nextBox();
        int tabs=4+(advising?1:0)+(creating?1:0)+(has(rentals+2)?1:0);
        float tab=776f/tabs-8, step=tab+8, at=16;
        if (advising) {
            button(c, at, 60, tab, 44, "★ " + w[1], suggesting, GOLD, trainers > 0 ? () -> suggesting = true : null);
            at += step;
        }
        button(c, at, 60, tab, 44, w[2], !suggesting && source == 0, TEXT, has(0) ? () -> show(0) : null);
        button(c, at + step, 60, tab, 44, w[3] + (inBox() ? " " + source : "") + (box > 0 ? "  ▸" : ""), inBox(), TEXT,
               box > 0 ? () -> show(box) : null);
        button(c, at + 2 * step, 60, tab, 44, w[4], !suggesting && source == rentals, TEXT,
               has(rentals) ? () -> show(rentals) : null);
        if (creating) {
            button(c, at + 3 * step, 60, tab, 44, w[28], !suggesting && source == rentals+1, TEXT,
                   has(rentals + 1) ? () -> show(rentals + 1) : null);
        }
        at += (creating?4:3)*step;
        if(has(rentals+2)) { button(c,at,60,tab,44,"My team",!suggesting && source==rentals+2,TEXT,()->show(rentals+2));at+=step; }
        button(c,at,60,tab,44,"Workshop",false,GOLD,this::openWorkshop);
        if (suggesting) advice(c, w, bottom);
        else list(c, w, bottom);
    }

    private void tray(Canvas c, float y) {
        int next = picked();
        for (int i = 0; i < 6; i++) {
            int entry = state[3 + i], place = i;
            float x = 16 + i * 129.2f;
            boolean open = state[1] <= READY;
            RectF b = area(c, x, y, 122, 84, false, entry == EMPTY || !open ? null : () -> send(REMOVE, place, entry));
            if (entry >= 0) {
                board.picture(c, entries[entry].mon.species, x + 33, y + 30, 54);
                center(c, entries[entry].name, x + 61, y + 69, 122, 17, TEXT);
            } else if (entry != EMPTY) {
                board.center(c, "?", b, 30, TEXT);
            } else {
                if (i == next && open) board.ring(c, b, GOLD);
                board.center(c, i == next ? "+" : Integer.toString(i + 1), b, i == next ? 34 : 22, i == next ? GOLD : DIM);
            }
            if (entry != EMPTY && open) center(c, "×", x + 107, y + 14, 40, 20, DIM);
        }
    }

    private void list(Canvas c, String[] w, float bottom) {
        tray(c, 112);
        int[] shown = new int[entries.length];
        int count = 0;
        for (int i = 0; i < entries.length; i++) if (entries[i].source == source) shown[count++] = i;
        int pages = Math.max(1, (count + PAGE - 1) / PAGE);
        page = Math.min(page, pages - 1);
        boolean[] star = new boolean[entries.length];
        Advice a = advice[filter];
        if (a != null && a.team != null) for (int m : a.team.members) star[m] = true;
        int picked = picked();
        float top = 204, step = (bottom - 54 - top) / 4, h = step - 7;
        if (count == 0) center(c, w[25], 400, (top + bottom) / 2, 700, 24, DIM);
        for (int i = 0; i < PAGE && page * PAGE + i < count; i++) {
            int entry = shown[page * PAGE + i];
            Entry e = entries[entry];
            float x = 16 + i % 3 * 258.6f, y = top + i / 3 * step, mid = y + h / 2;
            boolean mine = unique >= 0 && slot(entry) >= 0, blocked = !mine && blocked(entry);
            area(c, x, y, 251, h, mine, mine ? () -> send(REMOVE, slot(entry), entry)
                : blocked || picked == 6 ? null : () -> send(ADD, entry));
            board.picture(c, e.mon.species, x + 8, mid, 58);
            board.label(c, e.name, x + 76, mid - 15, blocked ? 104 : 130, 21, blocked ? DIM : TEXT);
            types(c, e.mon, x + 76, mid + 15, 112);
            board.right(c, "Lv. " + e.mon.level, x + 240, mid + 15, 50, 16, DIM);
            if (blocked) board.right(c, w[17], x + 240, mid - 15, 56, 15, DIM);
            else if (star[entry]) board.right(c, "★", x + 240, mid - 15, 30, 21, GOLD);
        }
        float y = bottom - 48;
        button(c, 16, y, 90, 48, "◀", false, TEXT, pages > 1 ? () -> page = (page + pages - 1) % pages : null);
        button(c, 114, y, 90, 48, "▶", false, TEXT, pages > 1 ? () -> page = (page + 1) % pages : null);
        board.label(c, (page + 1) + " / " + pages, 226, y + 24, 100, 19, DIM);
        board.label(c, picked + " " + w[6], 330, y + 24, 214, 19, TEXT);
        button(c, 560, y, 224, 48, w[5], state[2] != 0, TEXT, state[2] != 0 ? () -> send(ENTER) : null);
    }

    private void advice(Canvas c, String[] w, float bottom) {
        int filters = creating ? 4 : 3;
        float wide = 776f / filters;
        for (int i = 0; i < filters; i++) {
            int which = i;
            String name = i == CREATED ? w[28] : i == ALL && creating ? w[27] : w[7 + i];
            button(c, 16 + i * wide, 112, wide - 8, 40, name, filter == i, TEXT, () -> {
                filter = which;
                if (advice[which] == null) compute(which);
            });
        }
        Advice a = advice[filter];
        if (a == null || a.team == null) {
            center(c, a != null && a.done ? w[16] : w[15], 400, (160 + bottom) / 2, 700, 24, DIM);
            return;
        }
        TeamBuilder.Team team = a.team;
        float top = 160, step = (bottom - 112 - top) / 3, h = step - 8;
        for (int i = 0; i < team.members.length; i++) {
            Entry e = entries[team.members[i]];
            float x = 16 + i % 2 * 388, y = top + i / 2 * step, mid = y + h / 2, line = Math.min(30, h * .28f);
            area(c, x, y, 380, h, false, null);
            board.picture(c, e.mon.species, x + 8, mid, 76);
            board.label(c, e.name, x + 94, mid - line, 150, 23, TEXT);
            boolean rented = e.source >= rentals;
            String from = e.source == rentals+2 ? "Workshop" : e.source == rentals+1 ? w[28] : rented ? w[4] : e.source == 0 ? w[2] : w[3] + " " + e.source;
            board.right(c, from + "  Lv. " + e.mon.level, x + 368, mid - line, 118, 17, rented ? DIM : GREEN);
            types(c, e.mon, x + 94, mid, 270);
            float left = x + 94;
            for (int k = 0; k < 2; k++) {
                int place = team.bestMoves[i][k];
                if (place < 0) continue;
                int[] move = e.mon.moves[place];
                left += board.label(c, moveNames[move[Duel.NUMBER]], left, mid + line, Math.min(118, x + 290 - left), 17,
                                    BattlePanel.Board.typeColor(move[Duel.TYPE])) + 12;
            }
            board.right(c, "▲ " + team.uses[i] + " / " + trainers, x + 368, mid + line, 70, 20, GREEN);
        }
        int[] how = new int[3], colors = { GREEN, GOLD, WARN }, says = { 13, 14, 26 }; // strong, close, hard
        float y = bottom - 82, slot = Math.min(44, 352f / trainers);
        board.label(c, w[12], 16, y, 84, 18, DIM);
        for (int t = 0; t < trainers; t++) {
            double wins = team.trainers[t];
            int kind = wins >= TeamBuilder.STRONG ? 0 : wins >= TeamBuilder.CLOSE ? 1 : 2;
            how[kind]++;
            RectF b = new RectF(104 + t * slot, y - 20, 104 + t * slot + slot - 6, y + 20);
            board.surface(c, b, kind == 0, false);
            board.ring(c, b, colors[kind]);
            center(c, Integer.toString(t + 1), b.centerX(), y, slot + 16, Math.min(20, slot * .45f), colors[kind]);
        }
        float left = 470;
        for (int k = 0; k < 3; k++) {
            if (how[k] > 0) left += board.label(c, w[says[k]] + " " + how[k], left, y, 98, 18, colors[k]) + 14;
        }
        button(c, 16, bottom - 48, 376, 48, w[10], false, TEXT, this::another);
        int[] six = new int[6];
        Arrays.fill(six, EMPTY);
        System.arraycopy(team.members, 0, six, 0, team.members.length);
        button(c, 404, bottom - 48, 380, 48, w[11], true, TEXT, () -> {
            show(source);
            send(TAKE, six);
        });
    }

    // The game asks something on the upper screen. These are its buttons.
    private void question(Canvas c, String[] w, float bottom) {
        tray(c, 60);
        float keys = bottom - 190;
        area(c, 16, 156, 768, keys - 166, false, null);
        float mid = (146 + keys) / 2;
        if (state[1] == LEVELS) center(c, w[20], 400, mid - 32, 720, 26, WARN);
        center(c, w[19], 400, state[1] == LEVELS ? mid + 32 : mid, 720, 26, TEXT);
        button(c, 16, keys, 376, 90, "▲", false, TEXT, () -> send(BUTTON, KEY_UP));
        button(c, 408, keys, 376, 90, "▼", false, TEXT, () -> send(BUTTON, KEY_DOWN));
        button(c, 16, keys + 100, 376, 90, "B   " + w[22], false, TEXT, () -> send(BUTTON, KEY_B));
        button(c, 408, keys + 100, 376, 90, "A   " + w[21], true, TEXT, () -> send(BUTTON, KEY_A));
    }
}
