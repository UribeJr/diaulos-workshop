// Diaulos DS: personal records in the mini-games; the game itself keeps none. One for each game, from whoever plays by
// hand. Without the port's other parts, for tools/test_ds_mini_records.cpp; mini.cpp keeps the values as
// gDS.Record.Mini<game>.
#pragma once
#include "panel.h"

#include <algorithm>

class MiniRecords {
    int last = 0, ticks = 0;
    bool fresh = false, done[4]{};

    // The score that ends a game which is about being the first; its record is the time. 0: the most points win
    static int goal(int game) {
        switch (game) {
            case DS_MINI_PICHU:
            case DS_MINI_TOGEPI: return 100;
            case DS_MINI_DONPHAN: return DS_MINI_LAPS;
            default: return 0;
        }
    }

  public:
    // Once a picture, which is also once a step of the game (30 in a second). Returns a result to be proud of, or 0:
    // points, hearts or eggs at the end, or hundredths of a second to the goal
    int judge(const DsMiniGame& now) {
        if (now.game != last || now.phase == DS_MINI_HELP || now.phase == DS_MINI_COUNTDOWN) {
            last = now.game;
            ticks = 0;
            fresh = false;
            std::fill(done, done + 4, false);
            if (now.phase != DS_MINI_PLAY) return 0;
        }
        const int target = goal(now.game);
        int best = 0;
        for (int i = 0; i < 4; ++i) {
            if (!now.human[i]) continue;
            int value = 0;
            if (target == 0) {
                value = now.phase == DS_MINI_RESULT ? now.score[i] : 0;
            } else if (!done[i] && ticks > 0 && now.score[i] >= target) {
                done[i] = true;
                value = (ticks * 100 + 15) / 30;
            }
            if (value > 0 && (best == 0 || better(now.game, value, best))) best = value;
        }
        if (now.phase == DS_MINI_PLAY && !now.paused) ++ticks;
        return best;
    }
    static bool better(int game, int value, int than) { return than <= 0 || (goal(game) != 0 ? value < than : value > than); }
    void beaten() { fresh = true; }
    bool isFresh() const { return fresh; } // until the next round
};
