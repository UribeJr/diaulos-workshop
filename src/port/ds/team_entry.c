// Picking and registering the six on the lower screen (gDS.Pick). The team entry screen (fragment14) calls this once a
// frame. It publishes the Pokémon that may be picked and the party, and carries out the lower screen's taps with the
// game's own functions, only while the list takes buttons. Compiled with the game code. The other half is team_link.cpp.
#include <string.h>
#include <stdio.h>

#include "global.h"
#include "main_pool.h"
#include "moves.h"
#include "641E0.h"
#include "4420.h"
#include "4C2E0.h"
#include "585D0.h"
#include "615D0.h"
#include "638E0.h"
#include "6AA80.h"
#include "71E10.h"
#include "728D0.h"
#include "audio_cue_dispatch.h"
#include "fragments/battle_engine/fragment79.h"
#include "fragments/team_entry/fragment14.h"

#include "DiaulosPort.h"
#include "cheats.h"
#include "ds/panel.h"
#include "enhancements/battle_cards.h"
#include "enhancements/easy_rentals.h"
#include "enhancements/enhancements.h"
#include "enhancements/rental_table.h"
#include "hippodrome/rental_nav.h"
#include "rules/port_rules.h"
#include "ds/prime_cup.h"
#include "ds/tower.h"
#include "ds/workshop.h"
extern s32 Port_MoveIsLegal(s32 species, s32 move, s32 level);

extern s32 func_81304444(Fragment14PartyPanel* party, PartyPanelEntry* entry, s32 item);
extern s32 func_8130456C(Fragment14PartyPanel* party, PartyPanelEntry* entry);
extern s32 func_81304884(Fragment14PartyPanel* party, s32 item);
extern void func_813091E0(Fragment14RentalList* list);
extern s32 func_8160A8DC(PartyPanel* panel);
extern void func_8160A928(PartyPanel* panel, s32 slot);
extern s32 func_8004C4B0(s32 file); // loads a text file
extern s32 func_81601FA0(u8 item);
extern void Icon_LoadForPokemon(u8* icon, s32 arg1, u8* mon);
extern void* Port_GlcCup_LoadTable(void* archive, s32 file);
extern s32 Port_GlcCup_TableId(u16 code, s32 gym, s32 round2);

#define SLOTS 6
#define WORKSHOP(list) ((list)->deckCount + 2)
#define CREATED(list) ((list)->deckCount + 1) // the source of the created ones; the rentals have deckCount
#define MOVES 251
#define RENTAL_ROW 0x18
#define ID_RENTAL 5 // PartyPanelEntry.id[0]; the cartridge's port + 1 otherwise
#define LIST_CLOSED 2
#define LIST_INPUT 3
#define LIST_WAIT 4
#define LIST_CLOSING 6
#define PARTY_RETURN 12 // on its way back to the list
#define PARTY_PICKING 13
#define SFX_PICK 0x92 // (as the card's OK, func_81308F54)
#define SFX_REGISTER 0x98
#define SFX_BACK 3
#define SFX_ERROR 5
#define TEXT_RULES 0xF
#define TEXT_ROOMS 0x12
// The trainer sets: ROM archive 0xB, a count byte, then rows from +4: how many Pokémon at 4, their rental rows from 8
#define TRAINER_ARCHIVE 0xB
#define TRAINER_ROW 0x98
#define FAMILY_CUP 0x000
#define FAMILY_CASTLE 0x300
#define FAMILY_RIVAL 0x600
#define ROOM_ELITE_FOUR 0xE
#define ROOM_LANCE 0xF
#define CUP_POKE 1
#define CUP_CHALLENGE 2
#define POOL_STATE 0x4453504B // 'DSPK'

static DsTeamPool sPool;
static u8 sPlace[DS_TEAM_MONS]; // the entry's place in its deck or in the rental table
static PartyPanelEntry sEntry;
static s32 sStale = 1;
static int sWorkshop[WS_SLOTS][WS_FIELDS];

void DiaulosDsTeamReset(void) { sStale = 1; memset(sWorkshop, 0, sizeof sWorkshop); }

static BattleRules* Rules(const Fragment14RentalList* list) {
    return Port_CheatOnForPort(PORT_CHEAT_ANY_PARTY, list->controller) ? NULL : list->owner->data->unk_940;
}

static s32 ItemsAllowed(const Fragment14RentalList* list) {
    return ((list->owner->data->unk_940->unk_40 << 5) >> 31) != 0;
}

static s32 Power(const unk_func_80071E48_arg0* mon, u8 move) {
    switch (move) {
        case SEISMIC_TOSS:
        case NIGHT_SHADE: return -1; // the user's level
        case SONICBOOM: return -20;
        case DRAGON_RAGE: return -40;
        case HIDDEN_POWER: return BattleDamage_CalcHiddenPowerPower(mon->unk_16);
        case RETURN: return mon->unk_1C * 10 / 25;
        case FRUSTRATION: return (255 - mon->unk_1C) * 10 / 25;
        case FUTURE_SIGHT: return Move_GetPower(move) / 2; // (it comes late)
        case BEAT_UP:
        case BIDE:
        case STRUGGLE: return 0;
        default: return Move_GetPower(move);
    }
}

void DiaulosDsRate(DsRated* out, const void* record) {
    const unk_func_80071E48_arg0* mon = record;
    s32 k;
    memset(out, 0, sizeof *out);
    out->species = mon->unk_00;
    out->item = mon->unk_01;
    out->level = mon->unk_1D;
    out->stats[0] = mon->unk_28;
    out->stats[1] = mon->unk_2A;
    out->stats[2] = mon->unk_2C;
    out->stats[3] = mon->unk_2E;
    out->stats[4] = mon->unk_30;
    out->stats[5] = mon->unk_32;
    for (k = 0; k < 4; k++) {
        DsRatedMove* m = &out->moves[k];
        const u8 move = mon->unk_02[k];
        const u8 type = move == HIDDEN_POWER ? (u8)BattleDamage_CalcHiddenPowerType(mon->unk_16) : Move_GetType(move);
        if (move < 1 || move > MOVES) continue;
        m->type = PortEnh_HuType(type);
        m->power = (s16)Power(mon, move);
        m->accuracy = Move_GetAccuracy(move);
        m->physical = PortRule_MoveIsPhysical(type, move) != 0;
        m->effect = Move_GetEffect(move);
        m->chance = Move_GetEffectChance(move);
        m->number = move;
    }
}

static void LoadMoves(void) {
    s32 i;
    for (i = 1; i <= MOVES; i++) Port_TextToUtf8((const char*)Move_GetName((u8)i), sPool.moves[i], PORT_ENH_TEXT);
}

static void Add(const Fragment14RentalList* list, const u8* raw, s32 source, u8 place) {
    const unk_func_80071E48_arg0* mon = (const unk_func_80071E48_arg0*)raw;
    DsTeamMon* m = &sPool.mons[sPool.count];
    if (sPool.count >= DS_TEAM_MONS || mon->unk_00 < 1 || mon->unk_00 > DS_SPECIES) return;
    if (func_8007126C(Rules(list), mon->unk_00 - 1, mon->unk_1D) == 0) return;
    memset(m, 0, sizeof *m);
    m->source = (u8)source;
    DiaulosDsRate(&m->rated, mon);
    // (what Assign takes off does not count)
    if (m->rated.item != 0 && (!ItemsAllowed(list) || func_81601FA0(m->rated.item) == 0)) m->rated.item = 0;
    if (source < sPool.rentals || source == WORKSHOP(list)) Port_TextToUtf8(mon->unk_34, m->name, PORT_ENH_TEXT);
    sPlace[sPool.count++] = place;
}

// A created Pokémon: the rental's species and level, with good moves it can learn and the highest regular values
static void Create(const Fragment14RentalList* list, s32 place, u8* mon) {
    u8 row[RENTAL_ROW_SIZE];
    memcpy(row, list->table + RENTAL_ROWS + place * RENTAL_ROW_SIZE, sizeof row);
    memcpy(row + RENTAL_MOVES, Port_EasyRentals_Moves(row[RENTAL_SPECIES], row[RENTAL_LEVEL]), 4);
    row[RENTAL_ITEM] = 0;       // (FreeItem)
    memset(row + 9, 0xFF, 13);  // happiness, Stat Exp. and DVs
    Pokemon_FromPresetRecord(mon, row);
}


static void WorkshopMon(const int* v, u8* mon) {
    u8 row[WS_ROW];
    ws_row(v, row);
    Pokemon_FromPresetRecord(mon, row);
    if (v[14]) {
        char *name = ((unk_func_80071E48_arg0*)mon)->unk_34;
        for (int i=0;i<10;i++) name[i]=(char)v[i+14];
        name[10]=0;
    }
}

// Reject the whole import before changing the pool if any member is invalid.
static s32 ValidateWorkshop(const Fragment14RentalList* list, int vals[WS_SLOTS][WS_FIELDS]) {
    s32 count=0;
    for (int i=0;i<WS_SLOTS;i++) {
        const int* v=vals[i];
        if (!v[0]) continue;
        if (!ws_valid(v) || !func_8007126C(Rules(list), v[0]-1, v[1])) return -(100+i+1);
        if (v[2] && (!ItemsAllowed(list) || !func_81601FA0((u8)v[2]))) return -(200+i+1);
        for (int k=3;k<7;k++) if(v[k] && !Port_MoveIsLegal(v[0],v[k],v[1])) return -(300+i+1);
        for(int j=0;j<i;j++) if(vals[j][0] &&
            ((v[0]==vals[j][0] && Rules(list) && !Rules_AllowsDuplicateSpecies(list->owner->data->unk_940)) ||
            (v[2] && v[2]==vals[j][2]))) return -(400+i+1);
        count++;
    }
    return count ? count : -1;
}

// What a created Pokémon holds: the first of these that the cup allows and no one in the party has
static s32 FreeItem(const Fragment14RentalList* list, Fragment14PartyPanel* party) {
    static const u8 items[] = { 0x92, 0x6D, 0x03, 0x52, 0x49, 0x77, 0xAE, 0x54, 0xAD }; // Leftovers, MiracleBerry,
                          // BrightPowder, King's Rock, Quick Claw, Focus Band, Gold Berry, Mint Berry, Berry
    u32 i;
    if (!ItemsAllowed(list)) return 0;
    for (i = 0; i < sizeof items; i++) {
        if (func_81601FA0(items[i]) != 0 && func_81304884(party, items[i]) == 0) return items[i];
    }
    return 0;
}

static u8* OpenDeck(const Fragment14RentalList* list, s32 source) {
    if (list->slot < 0 || list->slot > 3 || GbSave_GetRecordListCount(list->slot, 0x21) < source) return NULL;
    return source == 0 ? Deck_Open(0x20, list->slot, 0, 0) : Deck_Open(0x21, list->slot, source - 1, 0);
}

// As the list reads one (func_8130785C)
static s32 ReadMon(const Fragment14RentalList* list, u8* deck, s32 source, u8 place, u8* mon) {
    if (Deck_SetCursor(deck, place) == 0 || Deck_ReadEntries(mon, 1, deck) == 0) return 0;
    if (source == 0) Pokemon_RecalcStats(mon);
    Port_LevelAdjust_Fit(Rules(list), mon);
    Pokemon_HealFully(mon);
    return 1;
}

static void Text(char* out, const char* text) {
    if (text != NULL) Port_TextToUtf8(text, out, PORT_ENH_TEXT);
}

static void LoadTitle(const unk_D_8009DF70_24* data) {
    const BattleRules* rules = data->unk_940;
    const s32 family = data->unk_950 & 0xFF00;
    s32 id = -1;
    if (DiaulosDsTowerActive()) {
        snprintf(sPool.title, sizeof(sPool.title), "Battle Tower");
        snprintf(sPool.room, sizeof(sPool.room), "Floor %d / Lv. %d", DiaulosDsTowerFloor(), DiaulosDsTowerLevel());
        return;
    }
    Text(sPool.title, rules->unk_3E >= 0 ? (const char*)Text_GetString(TEXT_RULES, rules->unk_3E) : rules->name);
    if (family == FAMILY_CUP ? (data->unk_950 & 0xFF) == CUP_POKE || DiaulosDsPrimeLeague(data->unk_950, data->unk_952) != 0
                             : family == FAMILY_CASTLE && Port_GlcCup_TableId(data->unk_950, data->unk_952, 0) < 0) {
        id = BattleSetup_GetRoomNameTextId(data->unk_952);
    }
    if (id < 0) return;
    main_pool_push_state(POOL_STATE); // (the text goes with the state, unless the game has it loaded)
    if (func_8004C4B0(TEXT_ROOMS)) Text(sPool.room, (const char*)Text_GetString(TEXT_ROOMS, id));
    main_pool_pop_state(POOL_STATE);
}

static void LoadSet(void* archive, s32 set) {
    static u8 mon[sizeof(unk_func_80071E48_arg0)] __attribute__((aligned(8)));
    u8* table = set >= 0 ? Port_GlcCup_LoadTable(archive, set) : NULL;
    s32 i, k;
    if (table == NULL) return;
    for (i = 0; i < table[0] && sPool.trainers < DS_TEAM_TRAINERS; i++) {
        u8* row = table + 4 + i * TRAINER_ROW;
        s32 found = 0;
        for (k = 0; k < row[4] && k < SLOTS; k++) {
            u8* record = row + 8 + k * RENTAL_ROW;
            if (record[0] < 1 || record[1] < 1 || record[1] > DS_SPECIES) continue;
            Pokemon_FromPresetRecord(mon, record);
            DiaulosDsRate(&sPool.foes[sPool.trainers][found++], mon);
        }
        if (found != 0) sPool.trainers++;
    }
    main_pool_try_free(table);
}

// The opponents of the whole run the team is for, as the battles will load them (fragment20)
static void LoadTrainers(const unk_D_8009DF70_24* data) {
    const s32 family = data->unk_950 & 0xFF00, round2 = data->unk_94C != 0;
    void* archive;
    if (family != FAMILY_CASTLE && family != FAMILY_RIVAL &&
        (family != FAMILY_CUP || (data->unk_950 & 0xFF) == CUP_CHALLENGE)) {
        return;
    }
    archive = BinArchive_Open((void*)(uintptr_t)RomTable_GetArchiveAddress(TRAINER_ARCHIVE), 0, 1, 0);
    if (archive == NULL) return;
    LoadSet(archive, BattleSetup_GetTrainerSetForRoom(data->unk_950, data->unk_952, round2));
    if (family == FAMILY_CASTLE && data->unk_952 == ROOM_ELITE_FOUR && Port_GlcCup_TableId(data->unk_950, data->unk_952, round2) < 0) {
        LoadSet(archive, BattleSetup_GetTrainerSetForRoom(data->unk_950, ROOM_LANCE, round2)); // no team entry before Lance (67F00.c)
    }
    main_pool_try_free(archive);
}

static void LoadPool(const Fragment14RentalList* list) {
    const unk_D_8009DF70_24* data = list->owner->data;
    const BattleRules* rules = Rules(list);
    static u8 mon[sizeof(unk_func_80071E48_arg0)] __attribute__((aligned(8)));
    s32 source, i;

    memset(&sPool, 0, sizeof sPool);
    sPool.rentals = list->deckCount;
    sPool.minLevel = rules != NULL ? rules->minLevel : 1;
    sPool.maxLevel = rules != NULL ? rules->maxLevel : 100;
    // (three at the highest level, or 600, is no limit)
    sPool.levelCap = rules != NULL && rules->levelSumLimit < 3 * rules->maxLevel ? rules->levelSumLimit : 0;
    sPool.unique = rules == NULL ? -1 : Rules_AllowsDuplicateSpecies(data->unk_940) == 0;
    sPool.registering = list->owner->party.unk_4DBC >= 0;
    sPool.round2 = data->unk_94C != 0;
    LoadTitle(data);
    LoadMoves();
    if(ItemsAllowed(list)) for(i=1;i<=250;i++) if(func_81601FA0((u8)i))
        Port_TextToUtf8((const char*)Item_GetName((u8)i),sPool.items[i],PORT_ENH_TEXT);
    for (source = 0; source < list->deckCount; source++) {
        const Fragment14RentalRow* row = &list->rows[source];
        u8* deck = row->count > 0 ? OpenDeck(list, source) : NULL;
        if (deck == NULL) continue;
        for (i = 0; i < row->count; i++) {
            if (ReadMon(list, deck, source, row->items[1][i], mon)) Add(list, mon, source, row->items[1][i]);
        }
        Deck_Close(deck);
    }
    for (i = 0; list->table != NULL && i < list->table[0]; i++) {
        Pokemon_FromPresetRecord(mon, list->table + 4 + i * RENTAL_ROW);
        Add(list, mon, list->deckCount, (u8)i);
    }
    sPool.create = DiaulosDsCreateOn();
    for (i = 0; sPool.create && list->table != NULL && i < list->table[0]; i++) {
        const s32 species = list->table[RENTAL_ROWS + i * RENTAL_ROW_SIZE + RENTAL_SPECIES];
        if (species < 1 || species > DS_SPECIES) continue;
        Create(list, i, mon);
        Add(list, mon, CREATED(list), (u8)i);
    }
    for (i=0;i<WS_SLOTS;i++) if(sWorkshop[i][0]) {
        WorkshopMon(sWorkshop[i], mon);
        Add(list, mon, WORKSHOP(list), (u8)i);
    }
    sPool.castle = (data->unk_950 & 0xFF00) == FAMILY_CASTLE;
    sPool.advice = DiaulosDsAdviceOn();
    if (sPool.advice) LoadTrainers(data);
    DiaulosDsSetTeamPool(&sPool);
}

// ---- the party ----

static s32 EntryOf(const PartyPanelEntry* entry) { // -1 empty, -2 none of the pool (the Missingno. rental)
    s32 i;
    if (entry->species == 0) return -1;
    for (i = 0; i < sPool.count; i++) {
        const s32 source = entry->id[0] == ID_RENTAL && entry->id[1] <= sPool.rentals ? sPool.rentals : entry->id[1];
        if (sPool.mons[i].source == source && sPlace[i] == entry->id[2] && sPool.mons[i].rated.species == entry->species) return i;
    }
    return -2;
}

// An entry as func_8130785C fills it, the icon included
static s32 BuildEntry(const Fragment14RentalList* list, s32 index) {
    const s32 source = index >= 0 && index < sPool.count ? sPool.mons[index].source : -1;
    if (source < 0) return 0;
    memset(&sEntry, 0, sizeof sEntry);
    if (source < list->deckCount) {
        u8* deck = OpenDeck(list, source);
        s32 read;
        if (deck == NULL) return 0;
        read = ReadMon(list, deck, source, sPlace[index], (u8*)&sEntry);
        Deck_Close(deck);
        if (!read) return 0;
    } else if (source == WORKSHOP(list)) {
        if (sPlace[index] >= WS_SLOTS || !sWorkshop[sPlace[index]][0]) return 0;
        WorkshopMon(sWorkshop[sPlace[index]], (u8*)&sEntry);
        sEntry.flags |= 4;
    } else {
        if (list->table == NULL || sPlace[index] >= list->table[0]) return 0;
        if (source == CREATED(list)) Create(list, sPlace[index], (u8*)&sEntry);
        else Pokemon_FromPresetRecord((u8*)&sEntry, list->table + 4 + sPlace[index] * RENTAL_ROW);
        sEntry.flags |= 4;
    }
    if (sEntry.species != sPool.mons[index].rated.species) return 0;
    Icon_LoadForPokemon(sEntry.icon, 0, (u8*)&sEntry);
    sEntry.id[0] = (u8)(source < list->deckCount ? list->slot + 1 : ID_RENTAL);
    sEntry.id[1] = (u8)source;
    sEntry.id[2] = sPlace[index];
    sEntry.id[3] = sEntry.species;
    if (!ItemsAllowed(list)) sEntry.item = 0;
    return 1;
}

// As func_81308E3C once the card was confirmed. An item the cup bans or that the party already holds stays behind.
static s32 Assign(Fragment14RentalList* list, s32 index) {
    Fragment14PartyPanel* party = &list->owner->party;
    const s32 count = func_8160A8DC(&party->base);
    s32 item;
    if (count >= SLOTS || !BuildEntry(list, index)) return 0;
    func_8160A928(&party->base, count);
    if (func_8130456C(party, &sEntry) == 0) return 0;
    item = sPool.mons[index].source == CREATED(list) ? FreeItem(list, party) : sEntry.item;
    if (item != 0 && (func_81601FA0((u8)item) == 0 || func_81304884(party, item) != 0)) item = 0;
    return func_81304444(party, &sEntry, item);
}

static s32 AddCue(const Fragment14RentalList* list) { return list->owner->party.unk_4DBC >= 0 ? SFX_REGISTER : SFX_PICK; }

// The list draws itself again and gives the buttons back once the party agrees (func_81303248).
static void Back(Fragment14RentalList* list) {
    list->state = LIST_WAIT;
    list->dirty = 1;
}

static void Remove(Fragment14RentalList* list, s32 slot) {
    Fragment14PartyPanel* party = &list->owner->party;
    const s32 last = func_8160A8DC(&party->base) - 1;
    s32 i;
    hu_rn_remove_slot(party->base.entries, last + 1, sizeof party->base.entries[0], slot);
    memset(&party->base.entries[last], 0, sizeof party->base.entries[last]);
    for (i = slot; i <= last; i++) party->base.flash[i] = 1;
    func_8160A928(&party->base, last); // the first empty slot, as after a pick
    party->state = PARTY_RETURN;
    party->dirty = 1;
    Back(list);
    Audio_PlayCue(SFX_BACK);
}

static void Take(Fragment14RentalList* list, const s32* entries) {
    Fragment14PartyPanel* party = &list->owner->party;
    s32 i, done = 0;
    for (i = 0; i < SLOTS; i++) {
        memset(&party->base.entries[i], 0, sizeof party->base.entries[i]);
        party->base.flash[i] = 1;
    }
    func_8160A928(&party->base, 0);
    for (i = 0; i < SLOTS; i++) {
        party->state = PARTY_PICKING; // (each pick leaves this state)
        done |= Assign(list, entries[i]);
        if (func_8160A8DC(&party->base) >= SLOTS) break;
    }
    if (party->state == PARTY_PICKING) { // the last one could not be read: go on picking
        func_8160A928(&party->base, func_8160A8DC(&party->base));
        party->state = PARTY_RETURN;
    }
    party->dirty = 1;
    Back(list);
    Audio_PlayCue(done ? AddCue(list) : SFX_ERROR);
}

// What Start asks for (func_813042E4)
static s32 CanEnter(const Fragment14RentalList* list) {
    const s32 count = func_8160A8DC(&list->owner->party.base);
    if ((list->owner->data->unk_940->unk_40 >> 31) != 0) return count >= 1;
    return Port_Enh_RentalNavigationEnabled() && count >= 3;
}

static void Tap(Fragment14RentalList* list, s32 action, const s32* values) {
    Fragment14PartyPanel* party = &list->owner->party;
    switch (action) {
        case DS_TEAM_ADD:
            if (Assign(list, values[0])) {
                Back(list);
                Audio_PlayCue(AddCue(list));
            } else {
                Audio_PlayCue(SFX_ERROR);
            }
            break;
        case DS_TEAM_REMOVE:
            // the slot and what the player saw in it: a second tap must not take the next one
            if (values[0] >= 0 && values[0] < SLOTS && values[1] != -1 &&
                EntryOf(&party->base.entries[values[0]]) == values[1]) {
                Remove(list, values[0]);
            }
            break;
        case DS_TEAM_ENTER:
            if (CanEnter(list)) func_813091E0(list);
            break;
        case DS_TEAM_TAKE:
            Take(list, values);
            break;
    }
}

static s32 Screen(const Fragment14RentalList* list) {
    switch (list->owner->party.state) {
        case PARTY_PICKING:
            return list->state == LIST_INPUT && list->nextState == 0 ? DS_TEAM_READY
                 : list->state == 11                                 ? DS_TEAM_REVIEW // the card of one
                                                                     : DS_TEAM_BUSY;
        case 4:
        case 11: return DS_TEAM_CONFIRM;
        case 7: return DS_TEAM_LEVELS;
        case 5:
        case 6: return DS_TEAM_NOTICE;
        case 9:
        case 10:
        case 14:
        case 17:
        case 18: return DS_TEAM_REVIEW; // cards and items
        default: return DS_TEAM_BUSY;
    }
}

void DiaulosDsTeamFrame(struct Fragment14State* screen) {
    Fragment14RentalList* list = &screen->list;
    const s32 party = screen->party.state;
    DsTeamState state;
    int values[SLOTS];
    s32 action, i;

    // Player 1 only, whose controller the lower screen belongs to
    if (!DiaulosDsTeamOn() || !DiaulosDsVisible() || list->controller != 0 || screen->data->unk_940 == NULL ||
        list->state < LIST_INPUT || list->state == LIST_CLOSING || party <= 3) { // (opening and closing)
        DiaulosDsTeamEnd();
        return;
    }
    if (sStale) {
        if (Screen(list) != DS_TEAM_READY) return;
        LoadPool(list);
        sStale = 0;
    }
    if (Screen(list) == DS_TEAM_READY) {
        int workshop[WS_SLOTS][WS_FIELDS];
        if (DiaulosDsTakeWorkshop(workshop)) {
            s32 result = func_8160A8DC(&list->owner->party.base) == 0 ? ValidateWorkshop(list, workshop) : -2;
            if (result > 0) { memcpy(sWorkshop, workshop, sizeof sWorkshop); LoadPool(list); }
            DiaulosDsWorkshopResult(result);
        }
        if ((action = DiaulosDsTakeTeam(values)) != 0) Tap(list, action, values);
    }
    state.screen = Screen(list);
    state.canEnter = CanEnter(list);
    for (i = 0; i < SLOTS; i++) state.team[i] = EntryOf(&screen->party.base.entries[i]);
    DiaulosDsSetTeam(&state);
}
