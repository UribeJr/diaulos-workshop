// The mini-games' records: c++ -std=c++17 -Isrc/port -Ihippodrome-utils/include tools/test_ds_mini_records.cpp -o /tmp/test-records && /tmp/test-records
#include <cstdio>
#ifndef __ANDROID__
#define __ANDROID__ // (panel.h has them only there)
#endif
#include "ds/mini_records.h"

static int failed = 0;
static void check(const char* what, int got, int want) {
    if (got != want) {
        ++failed;
        std::printf("%s: %d instead of %d\n", what, got, want);
    }
}
static DsMiniGame at(int game, int phase, int mine, int other) {
    DsMiniGame g{};
    g.game = game;
    g.phase = phase;
    g.human[1] = 1; // the second of the four plays, the computer has the rest
    g.score[1] = mine;
    g.score[0] = other;
    return g;
}

int main() {
    MiniRecords r;
    check("eggs during the game", r.judge(at(DS_MINI_CHANSEY, DS_MINI_PLAY, 30, 0)), 0);
    check("eggs at the end", r.judge(at(DS_MINI_CHANSEY, DS_MINI_RESULT, 45, 50)), 45);
    r.beaten();
    check("fresh", r.isFresh(), 1);

    r.judge(at(DS_MINI_TOGEPI, DS_MINI_COUNTDOWN, 0, 0));
    check("fresh is over", r.isFresh(), 0);
    for (int i = 0; i < 450; ++i) check("running", r.judge(at(DS_MINI_TOGEPI, DS_MINI_PLAY, 99, 100)), 0);
    DsMiniGame pause = at(DS_MINI_TOGEPI, DS_MINI_PLAY, 99, 100);
    pause.paused = 1;
    for (int i = 0; i < 90; ++i) r.judge(pause);
    check("finish after 15 s, the pause left out", r.judge(at(DS_MINI_TOGEPI, DS_MINI_PLAY, 100, 100)), 1500);
    check("once", r.judge(at(DS_MINI_TOGEPI, DS_MINI_PLAY, 100, 100)), 0);
    check("not again at the end", r.judge(at(DS_MINI_TOGEPI, DS_MINI_RESULT, 100, 100)), 0);

    r.judge(at(DS_MINI_DONPHAN, DS_MINI_HELP, 9, 9)); // (what the last round left)
    for (int i = 0; i < 300; ++i) r.judge(at(DS_MINI_DONPHAN, DS_MINI_PLAY, 8, 8));
    check("the lap of the last step", r.judge(at(DS_MINI_DONPHAN, DS_MINI_RESULT, 9, 8)), 1000);
    r.judge(at(DS_MINI_HITMONTOP, DS_MINI_COUNTDOWN, 0, 0));
    r.judge(at(DS_MINI_HITMONTOP, DS_MINI_PLAY, 4, 4));
    check("ring-outs count as points", r.judge(at(DS_MINI_HITMONTOP, DS_MINI_RESULT, 4, 3)), 4);
    r.judge(at(DS_MINI_PICHU, DS_MINI_COUNTDOWN, 0, 0));
    r.judge(at(DS_MINI_PICHU, DS_MINI_PLAY, 90, 90));
    check("lost race", r.judge(at(DS_MINI_PICHU, DS_MINI_RESULT, 90, 100)), 0);

    check("faster is better", MiniRecords::better(DS_MINI_PICHU, 900, 1000), 1);
    check("fewer points are not", MiniRecords::better(DS_MINI_FURRET, 9, 10), 0);
    check("the first always counts", MiniRecords::better(DS_MINI_PICHU, 900, 0), 1);
    if (failed == 0) std::puts("OK");
    return failed != 0;
}
