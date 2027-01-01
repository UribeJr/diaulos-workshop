package io.github.exusxt.diaulosds;

// The switches of the launcher's Diaulos DS page. Keep the bits aligned with src/port/ds/panel.h.
final class PanelOptions {
    static final int FOE = 1, ANIMATE = 2, DETAILS = 4, MATCHUP = 8, STAGES = 16, DEX = 32, TOOLS = 64, TEAM = 128, PICK = 256,
        BATTLE_ADVICE = 2048, TOUCH = 4096;

    // Times ten, as the game keeps it
    static String matchup(int tenths) {
        switch (tenths) {
            case 0: return "0×";
            case 2: return "¼×";
            case 5: return "½×";
            case 10: return "1×";
            case 20: return "2×";
            case 40: return "4×";
            default: return "";
        }
    }

    // Only interpolates between two HP values the game has already shown.
    static final class Bar {
        private String id;
        private float start, target;
        private long since;

        private float value(long now) {
            float t = Math.min(1f, (now - since) / 220f);
            return start + (target - start) * t;
        }

        float update(String key, float fraction, long now) {
            if (!key.equals(id)) {
                id = key;
                start = target = fraction;
            } else if (target != fraction) {
                start = value(now);
                target = fraction;
                since = now;
            }
            return value(now);
        }
    }
}
