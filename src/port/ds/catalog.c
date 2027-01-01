// The lower screen's Pokédex, compiled with the game code: names, types and base stats as the game has them now, with the
// battle rules and the text language that are on. Nothing here allocates: the species names are in the boot text.
#include <string.h>

#include "global.h"
#include "DiaulosPort.h"
#include "ds/panel.h"
#include "enhancements/battle_cards.h"
#include "rules/port_rules.h"

extern u8 Pokemon_GetBaseStat(u8 species, u8 stat);
extern u8 Pokemon_GetType1(u8 species);
extern u8 Pokemon_GetType2(u8 species);
extern u8 Type_GetEffectiveness(u8 type, u8 defender1, u8 defender2, s32 identified);
extern u8 D_80097E90[];
extern void Audio_PlayCry(s32 species, s32 kind);

#define TEXT_SPECIES_NAMES 0 // entry species - 1

void DiaulosDsFrame(void) {
    // the game's type ids in the order of hu_type
    static const u8 kTypes[DS_TYPES] = { 0, 1, 2, 3, 4, 5, 7, 8, 9, 20, 21, 22, 23, 24, 25, 26, 27, TYPE_FAIRY };
    static DsCatalog next;
    static s32 wait;
    const u8* entry;
    s32 i, k;

    DiaulosDsMiniFrame();
    if (!DiaulosDsVisible()) return;
    k = DiaulosDsTakeCry();
    if (k != 0) Audio_PlayCry(k, 0); // (as the game plays it, on the channel its cries have; the announcer has another)
    if (--wait > 0) return;
    wait = 60; // (rules and language change in menus only)
    if (Text_GetString(TEXT_SPECIES_NAMES, 0) == NULL) return;
    memset(&next, 0, sizeof(next));
    next.typeCount = DS_TYPES - 1;
    for (entry = PortRule_TypeChart(D_80097E90); entry[0] != 0xFF; entry += 3) {
        if (entry[0] == TYPE_FAIRY) next.typeCount = DS_TYPES;
    }
    for (i = 0; i < next.typeCount; i++) {
        for (k = 0; k < next.typeCount; k++) next.chart[i][k] = Type_GetEffectiveness(kTypes[i], kTypes[k], kTypes[k], 0);
    }
    for (i = 1; i <= DS_SPECIES; i++) {
        Port_TextToUtf8(Text_GetString(TEXT_SPECIES_NAMES, i - 1), next.names[i], PORT_ENH_TEXT);
        next.types[i][0] = PortEnh_HuType(Pokemon_GetType1((u8)i));
        next.types[i][1] = PortEnh_HuType(Pokemon_GetType2((u8)i));
        for (k = 0; k < 6; k++) next.stats[i][k] = Pokemon_GetBaseStat((u8)i, (u8)k);
    }
    DiaulosDsSetCatalog(&next);
}
