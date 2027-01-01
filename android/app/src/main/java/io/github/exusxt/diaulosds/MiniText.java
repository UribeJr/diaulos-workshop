package io.github.exusxt.diaulosds;

// What the lower screen knows by itself about the mini-games of Stadium 2. Without Android classes, for the test.
final class MiniText {
    // as DS_MINI_* in panel.h
    static final int GOLBAT = 1, HITMONTOP = 2, SCYTHER = 3, FURRET = 4, MR_MIME = 5, PICHU = 6, DONPHAN = 7, CLEFFA = 8,
        TOGEPI = 9, DELIBIRD = 10, CHANSEY = 11, EEVEE = 12, COUNT = 12;
    private static final int[] SPECIES = { 0, 42, 237, 123, 162, 122, 172, 232, 173, 175, 225, 113, 133 };

    private MiniText() {}

    static int species(int game) { return SPECIES[game]; }

    // What moves the player. The other games are played with buttons alone.
    static boolean stick(int game) {
        return game == GOLBAT || game == HITMONTOP || game == MR_MIME || game == TOGEPI || game == DELIBIRD;
    }
    static boolean arrows(int game) { return game == FURRET || game == PICHU || game == DONPHAN; }

    // The keys whose meaning the game's texts name, in their order (mini_games.c). Empty: the stick.
    static String[] keys(int game) {
        switch (game) {
            case PICHU: return new String[] { "▲ ▼ ◀ ▶", "A / B" };
            case CHANSEY: return new String[] { "L", "R" };
            case EEVEE: return new String[] { "A", "B" };
            case TOGEPI: case DELIBIRD: return new String[] { "" };
            case SCYTHER: case CLEFFA: return new String[] { "A" };
            default: return new String[] { stick(game) ? "" : "▲ ▼ ◀ ▶", "A" };
        }
    }

    static boolean percent(int game) { return game == PICHU || game == TOGEPI; }
    static String score(int game, int value) {
        return percent(game) ? value + " %" : game == GOLBAT ? "♥ " + value : game == DONPHAN ? value + " / 9" : Integer.toString(value);
    }
    // The first to the goal wins, so the record is a time (mini_records.h).
    static boolean race(int game) { return percent(game) || game == DONPHAN; }
    static String record(int game, int value) {
        return race(game) ? String.format(java.util.Locale.ROOT, "%.2f s", value / 100.0) : score(game, value);
    }

    // The game's text without its <tags>, on one line: it breaks its lines for its own screen.
    static String plain(String s) { return s.replaceAll("<[^>]*>", "").replaceAll("[\\s\u3000]+", " ").trim(); }
}
