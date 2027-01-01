package io.github.exusxt.diaulosds;

import android.graphics.Canvas;
import android.graphics.RectF;
import android.text.StaticLayout;
import android.text.TextPaint;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import org.json.JSONArray;
import org.json.JSONException;

// The running mini-game on the lower screen: how it is played, in the game's own words, the time, how everybody does
// and the personal record.
final class MiniGames {
    private static native int[] state(); // the fields of DsMiniGame (panel.h), null outside the games
    private static native byte[] texts();

    private static final int GAME = 0, PHASE = 1, PAUSED = 2, SECONDS = 3, TOURNAMENT = 4, GOAL = 5, LEVEL = 6, HUMAN = 7, WINS = 11,
        SCORE = 15, RECORD = 19, FRESH = 20;
    private static final int HELP = 0, RESULT = 3;
    private static final int GREEN = 0xff54d68a, RED = 0xffe5484d, KEY = 0xff2b46a8;
    private static final int[] COLORS = { 0xff7ba0ff, 0xff5fd06a, 0xffff7a70, 0xffe8b83e }; // as the games mark the four

    private final BattlePanel.Board board;
    private int[] now;
    private String title = "", help = "";
    private String[] actions = { "", "" };

    MiniGames(BattlePanel.Board board) { this.board = board; }

    boolean active() { return now != null; }
    boolean helps() { return active() && now[PHASE] == HELP; }

    // The game that wants its own buttons, or 0: before it, in its pause menu and after it, it takes the usual ones.
    int playing() {
        return active() && now[PAUSED] == 0 && now[PHASE] != HELP && now[PHASE] != RESULT ? now[GAME] : 0;
    }
    boolean menu() { return active() && !helps() && playing() == 0; }

    boolean poll() {
        int[] next = state();
        if (Arrays.equals(now, next)) return false;
        if (next != null && (now == null || now[GAME] != next[GAME])) {
            try {
                JSONArray all = new JSONArray(new String(texts(), StandardCharsets.UTF_8)), keys = all.getJSONArray(2);
                title = MiniText.plain(all.getString(0));
                help = MiniText.plain(all.getString(1));
                for (int i = 0; i < actions.length; i++) actions[i] = MiniText.plain(keys.getString(i));
            } catch (JSONException e) {
                next = null;
            }
        }
        now = next;
        return true;
    }

    private String word(String[] words) { return words[board.language()]; }

    // h: how much of the page is free
    void draw(Canvas c, float h) {
        int game = now[GAME];
        board.picture(c, MiniText.species(game), 14, 46, 76);
        boolean clock = now[SECONDS] >= 0;
        float room = clock ? 500 : 672;
        if (now[RECORD] > 0) {
            boolean fresh = now[FRESH] != 0;
            String word = word(fresh ? Words.NEW_RECORD : Words.RECORD), value = MiniText.record(game, now[RECORD]);
            float w = Math.min(200, Math.max(board.measure(word, 18), board.measure(value, 28))), edge = 104 + room + (clock ? 0 : 8);
            board.right(c, word, edge, 30, w, 18, fresh ? GREEN : BattlePanel.Board.DIM);
            board.right(c, value, edge, 61, w, 28, fresh ? GREEN : BattlePanel.Board.GOLD);
            room -= w + 18;
        }
        board.label(c, title, 104, 34, room, 30, BattlePanel.Board.TEXT);
        StringBuilder rule = new StringBuilder();
        boolean com = false;
        for (int i = 0; i < 4; i++) com |= now[HUMAN + i] == 0;
        if (now[TOURNAMENT] != 0) rule.append(word(Words.COINS).replace("#", Integer.toString(now[GOAL])));
        if (com && now[LEVEL] >= 0 && now[LEVEL] < 4) { // four levels, the last is the hardest
            rule.append(rule.length() == 0 ? "COM  " : "   ·   COM  ");
            for (int i = 0; i < 4; i++) rule.append(i <= now[LEVEL] ? '★' : '☆');
        }
        board.label(c, rule.toString(), 104, 69, room, 19, BattlePanel.Board.DIM);
        if (clock) {
            board.right(c, word(Words.TIME), 694, 46, 80, 20, BattlePanel.Board.DIM);
            board.right(c, Integer.toString(now[SECONDS]), 784, 46, 80, 52, now[SECONDS] <= 5 ? RED : BattlePanel.Board.GOLD);
        }
        float top = 92;
        if (!helps()) {
            float cards = Math.min(146, h - top - 10);
            scores(c, top, cards);
            top += cards + 14;
        }
        if (h - top > 150) howTo(c, top, h - 12);
    }

    private void scores(Canvas c, float top, float h) {
        int best = 0, worst = Integer.MAX_VALUE, game = now[GAME];
        for (int i = 0; i < 4; i++) {
            best = Math.max(best, now[SCORE + i]);
            worst = Math.min(worst, now[SCORE + i]);
        }
        for (int i = 0; i < 4; i++) {
            float x = 14 + i * 196, mid = top + h / 2;
            int score = now[SCORE + i];
            boolean human = now[HUMAN + i] != 0;
            RectF b = new RectF(x, top, x + 184, top + h);
            board.surface(c, b, human, false);
            if (score == best && best > worst) board.ring(c, b, BattlePanel.Board.GOLD);
            board.label(c, human ? (i + 1) + "P" : "COM", x + 14, top + 26, 70, 21, COLORS[i]);
            if (now[TOURNAMENT] != 0) board.right(c, "● " + now[WINS + i], x + 170, top + 26, 90, 21, BattlePanel.Board.GOLD); // (coins)
            board.label(c, MiniText.score(game, score), x + 14, mid + 8, 156, 38, BattlePanel.Board.TEXT);
            if (MiniText.percent(game)) board.meter(c, x + 14, top + h - 30, 156, score / 100f, GREEN);
            else if (game == MiniText.DONPHAN) board.meter(c, x + 14, top + h - 30, 156, score / 9f, GREEN);
        }
    }

    private void howTo(Canvas c, float top, float bottom) {
        board.surface(c, new RectF(14, top, 786, bottom), false, false);
        String[] keys = MiniText.keys(now[GAME]);
        float x = 32, y = bottom - 38;
        for (int i = 0; i < keys.length; i++) {
            float w = Math.max(48, board.measure(keys[i], 23) + 28);
            board.surface(c, new RectF(x, y - 24, x + w, y + 24), KEY, false, false);
            if (keys[i].isEmpty()) board.stick(c, x + w / 2, y);
            else board.label(c, keys[i], x + (w - board.measure(keys[i], 23)) / 2, y, w, 23, BattlePanel.Board.TEXT);
            x += w + 12;
            if (!actions[i].equals(keys[i])) x += board.label(c, actions[i], x, y, 377 - w - 26, 23, BattlePanel.Board.TEXT);
            x += 34;
        }
        float room = bottom - 76 - (top + 18);
        TextPaint text = new TextPaint(android.graphics.Paint.ANTI_ALIAS_FLAG);
        text.setTypeface(android.graphics.Typeface.create("sans-serif-medium", android.graphics.Typeface.NORMAL));
        text.setColor(BattlePanel.Board.TEXT);
        StaticLayout layout;
        int size = 31;
        do {
            text.setTextSize(size--);
            layout = StaticLayout.Builder.obtain(help, 0, help.length(), text, 736).setLineSpacing(4, 1).build();
        } while (layout.getHeight() > room && size > 12);
        c.save();
        c.translate(32, top + 18);
        layout.draw(c);
        c.restore();
    }
}
