#ifndef DIAULOS_TOWER_H
#define DIAULOS_TOWER_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DS_TOWER_TEXT_ARCHIVE 0x7FFE
#define DS_TOWER_BLOCK 8
#define DS_TOWER_GOAL 50
typedef struct DsTowerRecord { int streak, best, wins, losses; unsigned seed; } DsTowerRecord;
static inline int DsTowerValidLevel(int level) { return level == 25 || level == 50 || level == 75 || level == 100; }
static inline int DsTowerBoss(int floor) { return floor > 0 && floor % 5 == 0 ? (floor / 5 - 1) % 10 : -1; }
static inline int DsTowerTier(int floor) { return floor >= 31 ? 3 : floor >= 21 ? 2 : floor >= 11 ? 1 : 0; }
static inline int DsTowerWinResult(int result) { return result == 0 || result == 4; }
static inline void DsTowerRecordResult(DsTowerRecord* r, int win) {
    if (win) {
        if (r->streak < 999999) ++r->streak;
        if (r->wins < 999999999) ++r->wins;
        if (r->streak > r->best) r->best = r->streak;
    } else {
        r->streak = 0;
        if (r->losses < 999999999) ++r->losses;
        ++r->seed;
    }
}
#ifdef __ANDROID__
void DiaulosDsTowerRequest(int level);
int DiaulosDsTowerPending(void);
int DiaulosDsTowerBegin(void);
void DiaulosDsTowerEnd(void);
int DiaulosDsTowerActive(void);
int DiaulosDsTowerLevel(void);
int DiaulosDsTowerFloor(void);
int DiaulosDsTowerBlockStart(void);
unsigned DiaulosDsTowerSeed(void);
unsigned DiaulosDsTowerGeneration(void);
int DiaulosDsTowerIndex(void);
void DiaulosDsTowerAdvance(void);
int DiaulosDsTowerResult(int result);
int DiaulosDsTowerLoad(const char* save, int level, DsTowerRecord* out);
uint8_t* DiaulosDsTowerTable(void* archive);
const char* DiaulosDsTowerBossName(int floor);
#else
static inline int DiaulosDsTowerPending(void) { return 0; }
static inline int DiaulosDsTowerBegin(void) { return 0; }
static inline void DiaulosDsTowerEnd(void) {}
static inline int DiaulosDsTowerActive(void) { return 0; }
static inline int DiaulosDsTowerLevel(void) { return 0; }
static inline int DiaulosDsTowerFloor(void) { return 0; }
static inline int DiaulosDsTowerIndex(void) { return 0; }
static inline void DiaulosDsTowerAdvance(void) {}
static inline int DiaulosDsTowerResult(int result) { (void)result; return 0; }
#endif
#ifdef __cplusplus
}
#endif
#endif
