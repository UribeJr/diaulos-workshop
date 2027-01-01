// Diaulos DS: the Prime Cup with four leagues (prime_cup.c, docs/DIAULOS_DS.md). The upstream files call only these
// functions; away from Android each of them is empty.
#ifndef DIAULOS_DS_PRIME_CUP_H
#define DIAULOS_DS_PRIME_CUP_H

#include <stdint.h>

#ifdef __ANDROID__
#ifdef __cplusplus
extern "C" {
#endif
int DiaulosDsPrimeCupOn(void); // gDS.PrimeCup (panel.cpp): only what the cup select screen offers
// A league is the Prime Cup's mode with a ball in the room, 1-4; the game's own Prime Cup has room 0. So a cup that has
// begun stays what it is, whatever the switch says later.
int32_t DiaulosDsPrimeLeague(uint16_t code, int32_t room);                  // 1-4, 0: not a league
int32_t DiaulosDsPrimeTableId(uint16_t code, int32_t room, int32_t round2); // -1: not a league
uint8_t* DiaulosDsPrimeTable(int32_t file);                                 // NULL: not one of its tables
const char* DiaulosDsPrimeText(int32_t file, int32_t entry);                // NULL: the game's own text
int32_t DiaulosDsPrimeCleared(int32_t round2);                              // bits 0-3: the leagues won
void DiaulosDsPrimeWon(int32_t league, int32_t round2);
#ifdef __cplusplus
}
#endif
#else
static inline int DiaulosDsPrimeCupOn(void) { return 0; }
static inline int32_t DiaulosDsPrimeLeague(uint16_t code, int32_t room) { (void)code, (void)room; return 0; }
static inline int32_t DiaulosDsPrimeTableId(uint16_t code, int32_t room, int32_t round2) {
    (void)code, (void)room, (void)round2;
    return -1;
}
static inline uint8_t* DiaulosDsPrimeTable(int32_t file) { (void)file; return 0; }
static inline const char* DiaulosDsPrimeText(int32_t file, int32_t entry) { (void)file, (void)entry; return 0; }
static inline int32_t DiaulosDsPrimeCleared(int32_t round2) { (void)round2; return 0; }
static inline void DiaulosDsPrimeWon(int32_t league, int32_t round2) { (void)league, (void)round2; }
#endif

#define DS_PRIME_FIRST_TABLE 82 // after the archive's 72 and the castle Cup format's 10 (glc_cups.c)
#define DS_PRIME_TABLES 8       // four leagues x two rounds

#endif
