// Independent Tower checkpoint. Never read or write the native Stadium suspend slot here.
#include "ds/tower.h"
extern const char* Port_FlashFilePath(void);
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

static int requested, active, floorNumber, blockStart;
static unsigned runSeed, generation;
static int resultRecorded, previousWin;
static DsTowerRecord record;
static char path[4096];
static const char* bosses[] = {"Falkner", "Bugsy", "Whitney", "Morty", "Chuck", "Jasmine", "Pryce", "Clair", "Lance", "Red"};
const char* DiaulosDsTowerBossName(int floor) { int i = DsTowerBoss(floor); return i < 0 ? "" : bosses[i]; }
static int MakePath(char* dest, size_t size, const char* save, int level) {
    if (!save || !*save || !DsTowerValidLevel(level)) return 0;
    int n = snprintf(dest, size, "%s.tower-%d", save, level);
    return n > 0 && (size_t)n < size;
}
int DiaulosDsTowerLoad(const char* save, int level, DsTowerRecord* out) {
    char name[4096];
    DsTowerRecord r = {0, 0, 0, 0, 1};
    *out = r;
    if (!MakePath(name, sizeof(name), save, level)) return 0;
    FILE* f = fopen(name, "r");
    if (!f) return errno == ENOENT;
    int ok = fscanf(f, "tower1 %d %d %d %d %u", &r.streak, &r.best, &r.wins, &r.losses, &r.seed) == 5;
    fclose(f);
    if (!ok || r.streak < 0 || r.best < r.streak || r.best > 999999 || r.wins < r.best ||
        r.wins > 999999999 || r.losses < 0 || r.losses > 999999999) return 0;
    *out = r;
    return 1;
}
static int Store(const DsTowerRecord* r) {
    char temp[sizeof(path) + 8];
    if (snprintf(temp, sizeof(temp), "%s.tmp", path) >= (int)sizeof(temp)) return 0;
    FILE* f = fopen(temp, "w");
    if (!f) return 0;
    int ok = fprintf(f, "tower1 %d %d %d %d %u\n", r->streak, r->best, r->wins, r->losses, r->seed) > 0;
    if (fflush(f) != 0 || fsync(fileno(f)) != 0) ok = 0;
    if (fclose(f) != 0) ok = 0;
    if (ok && rename(temp, path) == 0) return 1;
    unlink(temp);
    return 0;
}
void DiaulosDsTowerRequest(int level) { active = 0; requested = DsTowerValidLevel(level) ? level : 0; }
int DiaulosDsTowerPending(void) { return requested; }
int DiaulosDsTowerBegin(void) {
    const char* save = Port_FlashFilePath();
    int level = requested;
    active = 0;
    if (!MakePath(path, sizeof(path), save, level) || !DiaulosDsTowerLoad(save, level, &record)) return 0;
    active = level;
    runSeed = record.seed;
    floorNumber = record.streak + 1;
    blockStart = record.streak; // native cup begins at row zero, even on resume
    resultRecorded = previousWin = 0;
    ++generation;
    return active;
}
void DiaulosDsTowerEnd(void) { active = 0; }
int DiaulosDsTowerActive(void) { return active != 0; }
int DiaulosDsTowerLevel(void) { return active; }
int DiaulosDsTowerFloor(void) { return floorNumber; }
int DiaulosDsTowerBlockStart(void) { return blockStart; }
unsigned DiaulosDsTowerSeed(void) { return runSeed; }
unsigned DiaulosDsTowerGeneration(void) { return generation; }
int DiaulosDsTowerIndex(void) { return floorNumber - blockStart - 1; }
void DiaulosDsTowerAdvance(void) {
    floorNumber = record.streak + 1;
    resultRecorded = 0;
}
int DiaulosDsTowerResult(int result) {
    if (!active) return 0;
    if (resultRecorded) return previousWin;
    DsTowerRecord next = record;
    int win = DsTowerWinResult(result);
    DsTowerRecordResult(&next, win);
    if (!Store(&next)) {
        fprintf(stderr, "[tower] could not save progress: %s\n", path);
        return 0;
    }
    record = next;
    resultRecorded = 1;
    previousWin = win;
    return win;
}
