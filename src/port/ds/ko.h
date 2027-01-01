// Switch after a KO, between ko.c and battle.c (the game's side; its hooks are in panel.h)
#ifndef DIAULOS_DS_KO_H
#define DIAULOS_DS_KO_H

#include "global.h"

s32 DiaulosDsPlayerCommands(s32 s); // one human trainer with one controller against the COM, in a battle being played
int DiaulosDsKoState(void);         // DS_KO_*
int DiaulosDsKoNext(void);          // the species the COM sends in, 0 while it is not to be told
void DiaulosDsKoStay(void);
void DiaulosDsNoChoice(s32 s);      // battle.c: a turn in which side s is not asked for anything

#endif
