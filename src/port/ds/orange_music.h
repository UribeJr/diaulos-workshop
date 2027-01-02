// Select existing Stadium 2 audio events only; soundtrack remains in the user's ROM.
#ifndef DIAULOS_ORANGE_MUSIC_H
#define DIAULOS_ORANGE_MUSIC_H
// Native Castle node numbering from game/src/67F00.c (func_80067930).
enum { ORANGE_MUSIC_AZALEA = 2, ORANGE_MUSIC_MISTY = 14, ORANGE_MUSIC_LANCE = 11 };
// The native Castle driver translates the selected node + row to its music bank/track.
// Rooms 5–8: two ordinary trainer battles, then a Kanto leader cue.
// Room 9: Drake's champion fight uses Lance's final boss cue.
static inline int OrangeMusicSelection(int gym, int battle, int *node, int *row) {
    if (gym >= 5 && gym <= 8 && battle >= 0 && battle < 3) {
        *node = battle < 2 ? ORANGE_MUSIC_AZALEA : ORANGE_MUSIC_MISTY;
        *row = battle < 2 ? battle : 0;
        return 1;
    }
    if (gym == 9 && battle == 0) {
        *node = ORANGE_MUSIC_LANCE;
        *row = 0;
        return 1;
    }
    return 0;
}
#endif
