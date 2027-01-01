// The lower screen's side of the battle, compiled with the game code: what the cards need beyond the summary bars'
// view, and entering a touched move or Pokémon through the functions the game's own menus call. Modelled on
// enhancements/order_queue.c, so the game checks each order as usual.
#include <string.h>

#include "global.h"
#include "controller.h"
#include "moves.h"
#include "status.h"
#include "4C2E0.h"
#include "638E0.h"
#include "fragments/battle_engine/fragment79.h"
#include "fragments/battle_order_select/fragment12.h"

#include "DiaulosPort.h"
#include "ds/ko.h"
#include "ds/panel.h"
#include "enhancements/gags.h"
#include "enhancements/battle_cards.h"
#include "enhancements/order_queue.h"
#include "rules/port_rules.h"

extern char* Type_GetName(u8 type);
extern u8 Pokemon_GetType1(u8 species);
extern u8 Pokemon_GetType2(u8 species);
extern u8 Type_GetEffectiveness(u8 type, u8 defender1, u8 defender2, s32 identified);
extern u8 Move_GetPower(u8 move);
extern u8 Move_GetAccuracy(u8 move);
extern const char* Port_TextLanguageCode(void); // language_rom.h

// sSideSelectionStates[side].menuPhase
#define PHASE_COMMAND 1 // the command bar
#define PHASE_FIGHT 2   // to 4: the fight menu
#define PHASE_PARTY 5   // to 7: the Pokémon menu
#define PHASE_QUIT 8
#define PHASE_ERROR 9   // "It has no PP left" and so on, until a button is pressed
#define PHASE_CHOSEN 11 // and up
#define KIND_COMMAND 1  // rootMenuKind: the command bar can be returned to
#define KIND_SWITCH 5   // the next Pokémon has to come in
#define KIND_NO_CHOICE 12
// sBattlePhase
#define BATTLE_COMMAND 1

#define SLOTS 6

// Frames a menu stays open before the touched entry is picked, so the picture shows what happens
#define MENU_FRAMES 5
#define GIVE_UP_FRAMES 90

static struct {
    s32 touch; // DS_MOVE.. or DS_SWITCH.., 0 none
    s32 open;  // frames until the pick once the menu is open
    s32 age;
} sOrder;

// The engine works a turn out before the screen shows it. Only while the player chooses do both agree, so stages, types
// and Foresight are taken then and stay until the next choice, for the party rows they were read from.
static struct {
    s8 row; // -1 nothing yet
    s8 stages[7];
    u8 types[2];
    u8 identified;
    u8 blocked[4], lock, held; // as in DsView
} sSeen[2] = { { -1 }, { -1 } };

// What the cards know, by party row, from the last published view
static struct {
    u8 sentOut, gender;
} sKnown[2][SLOTS];

static DsFight sFight;
static s32 sFightAge = 99; // pictures since it was filled

// Whether the side's Pokémon could be switched out: what BattleSelection_HandlePartyChoice asks
static s32 Held(s32 s) {
    return sSideSelectionStates[s].rootMenuKind != KIND_SWITCH &&
           ((sBattleActiveMons[!s]->subStatus5 & SUBSTATUS5_CANT_ESCAPE) || PortRule_TrapKeepsIn(s, sBattleActiveMons[s]->unk_1B));
}

static s32 Usable(const BattleMonRuntime* mon, s32 k) {
    return mon->moves[k] != 0 && (mon->pp[k] & 0x3F) != 0 && mon->moves[k] != mon->disabledMove;
}

static s32 SlotOf(const BattleMonRuntime* mon, u8 move) { // from 1, 0 none
    s32 k;
    for (k = 0; k < 4; k++) {
        if (move != 0 && mon->moves[k] == move) return k + 1;
    }
    return 0;
}

// What keeps side s from choosing freely. menu: the command menu comes up (Battle_CanSelectTurnAction)
static void SampleLocks(s32 s, s32 menu) {
    const BattleMonRuntime* mon = sBattleActiveMons[s];
    const s32 encored = (mon->subStatus5 & SUBSTATUS5_ENCORED) ? SlotOf(mon, mon->unk_26[1]) : 0;
    s32 k;
    sSeen[s].row = (s8)sBattleTeams[s]->activePartyIndex;
    sSeen[s].held = sBattleActivePartyMons[s]->hp != 0 && Held(s);
    sSeen[s].lock = DS_LOCK_NONE;
    for (k = 0; k < 4; k++) {
        sSeen[s].blocked[k] = mon->moves[k] != 0 && (mon->moves[k] == mon->disabledMove || (encored != 0 && encored != k + 1));
    }
    if (sBattleActivePartyMons[s]->hp == 0 || sSideSelectionStates[s].rootMenuKind == KIND_SWITCH) {
        memset(sSeen[s].blocked, 0, sizeof sSeen[s].blocked);
    } else if (!menu) {
        sSeen[s].lock = (mon->subStatus4 & SUBSTATUS4_RECHARGE) ? DS_LOCK_RECHARGE
                      : (mon->subStatus3 & SUBSTATUS3_CHARGED) ? DS_LOCK_CHARGED
                      : (mon->subStatus3 & SUBSTATUS3_RAMPAGE) || (mon->subStatus1 & SUBSTATUS1_ROLLOUT) ||
                        (mon->subStatus4 & SUBSTATUS4_RAGE) ? DS_LOCK_GOES_ON
                                                            : DS_LOCK_HOLDS; // (a rule: Wrap as its user)
    } else if (mon->subStatus3 & SUBSTATUS3_BIDE) {
        sSeen[s].lock = DS_LOCK_BIDE;
    } else if (mon->unk_1B > 0 && !PortRule_TrapHurts() && SlotOf(mon, RAPID_SPIN) == 0) {
        sSeen[s].lock = DS_LOCK_HELD; // (the same rule, as its target)
    } else if (Battle_HasUsableMove((u8)s) == 0) {
        sSeen[s].lock = DS_LOCK_NO_MOVES;
    } else if (encored != 0 && !Usable(mon, encored - 1)) {
        sSeen[s].lock = DS_LOCK_ENCORE; // (any other move the menu takes turns into that one)
    }
}

void DiaulosDsNoChoice(int32_t s) {
    if (sBattleActiveMons[0] != NULL && sBattleActiveMons[1] != NULL && DiaulosDsVisible() && DiaulosDsPlayerCommands(s)) SampleLocks(s, 0);
}

// The place DS_PASS confirms: one the menu takes
static s32 PassSlot(const BattleMonRuntime* mon) {
    s32 k, any = -1;
    for (k = 0; k < 4; k++) {
        if (Usable(mon, k)) return k;
        if (any < 0 && mon->moves[k] != 0) any = k;
    }
    return any;
}

static u8 Status(u8 condition, s32 toxic) { // hu_status
    if (condition & STATUS_SLEEP_MASK) return HU_STATUS_SLEEP;
    if (condition & STATUS_POISON) return toxic ? HU_STATUS_TOXIC : HU_STATUS_POISON;
    if (condition & STATUS_PARALYSIS) return HU_STATUS_PARALYSIS;
    if (condition & STATUS_FREEZE) return HU_STATUS_FREEZE;
    return condition & STATUS_BURN ? HU_STATUS_BURN : HU_STATUS_NONE;
}

static void Fighter(DsFighter* out, s32 s, s32 row) {
    const BattleTeam* team = sBattleTeams[s];
    const BattleMonRuntime* mon = sBattleActiveMons[s];
    BattleMon now = team->party[row];
    const s32 active = row == team->activePartyIndex;
    s32 i;
    if (active) {
        memcpy(now.moves, mon->moves, 4);
        now.dvs = mon->dvs;
        now.attack = mon->unmodifiedAttack;
        now.defense = mon->unmodifiedDefense;
        now.speed = mon->unmodifiedSpeed;
        now.specialAttack = mon->unmodifiedSpecialAttack;
        now.specialDefense = mon->unmodifiedSpecialDefense;
    }
    DiaulosDsRate(&out->rated, &now);
    out->types[0] = PortEnh_HuType(active ? mon->type1 : Pokemon_GetType1(now.species));
    out->types[1] = PortEnh_HuType(active ? mon->type2 : Pokemon_GetType2(now.species));
    out->hp = now.hp;
    out->status = Status(now.statusCondition, active && (mon->subStatus5 & SUBSTATUS5_TOXIC));
    out->gender = sKnown[s][row].gender;
    out->flags = (active ? DS_F_OUT : 0) | (active || sKnown[s][row].sentOut ? DS_F_SEEN : 0);
    for (i = 0; i < 4; i++) out->pp[i] = (active ? mon->pp[i] : now.pp[i]) & 0x3F;
    if (!active || now.hp == 0) return;
    for (i = 0; i < 7; i++) out->stages[i] = (s8)(mon->statStages[i] - 7);
    out->poison = (u8)(mon->unk_13[1] + 1);
    out->substitute = (mon->subStatus4 & SUBSTATUS4_SUBSTITUTE) ? mon->substituteHp : 0;
    out->last = (u8)SlotOf(mon, mon->unk_26[1]);
    out->disabled = (u8)SlotOf(mon, mon->disabledMove);
    if (mon->subStatus5 & SUBSTATUS5_ENCORED) out->encored = out->last;
    if (mon->subStatus3 & SUBSTATUS3_CHARGED) out->charging = (u8)SlotOf(mon, team->unk_001);
    else if ((mon->subStatus3 & SUBSTATUS3_RAMPAGE) || (mon->subStatus1 & SUBSTATUS1_ROLLOUT)) out->locked = (u8)SlotOf(mon, team->unk_001);
    out->count = (mon->subStatus1 & SUBSTATUS1_ROLLOUT) ? mon->unk_12 : mon->unk_13[5];
    out->protects = mon->unk_13[6];
    out->perish = (mon->subStatus1 & SUBSTATUS1_PERISH_SONG) ? mon->unk_13[4] : 0;
    out->flags |= (mon->subStatus3 & SUBSTATUS3_CONFUSED ? DS_F_CONFUSED : 0) | (mon->subStatus4 & SUBSTATUS4_LEECH_SEED ? DS_F_SEEDED : 0) |
                  (mon->subStatus4 & SUBSTATUS4_RECHARGE ? DS_F_RECHARGING : 0) | (mon->subStatus1 & SUBSTATUS1_CURSE ? DS_F_CURSED : 0) |
                  (mon->subStatus1 & SUBSTATUS1_NIGHTMARE ? DS_F_NIGHTMARE : 0) | (mon->subStatus1 & SUBSTATUS1_IN_LOVE ? DS_F_IN_LOVE : 0) |
                  (mon->subStatus4 & SUBSTATUS4_FOCUS_ENERGY ? DS_F_FOCUSED : 0) | (mon->subStatus2 & SUBSTATUS2_CURLED ? DS_F_CURLED : 0) |
                  (mon->subStatus5 & SUBSTATUS5_LOCK_ON ? DS_F_AIMED_AT : 0) | (mon->unk_1B > 0 ? DS_F_TRAPPED : 0);
}

// The battle for the advice. Only what is no free choice is left out: a turn without one, and the question after a KO
static void Fight(s32 me) {
    const s32 kind = sSideSelectionStates[me].rootMenuKind;
    const u8* context = (const u8*)sBattleContext;
    DsFight* f = &sFight;
    s32 n, row, out = 0;
    if (!DiaulosDsBattleAdviceOn() || (kind != KIND_COMMAND && kind != KIND_SWITCH) ||
        sSideSelectionStates[me].menuPhase >= PHASE_CHOSEN || DiaulosDsKoState() != DS_KO_NONE || Port_Gags_MetronomeMode() ||
        (kind == KIND_COMMAND && sBattleActivePartyMons[!me]->hp == 0)) { // (both can fall at once)
        return;
    }
    if (kind == KIND_COMMAND && sSeen[me].lock != DS_LOCK_NONE && sSeen[me].lock != DS_LOCK_NO_MOVES) return;
    memset(f, 0, sizeof *f);
    f->replacing = kind == KIND_SWITCH;
    f->passing = f->replacing && sBattleActivePartyMons[me]->hp != 0;
    f->held = sSeen[me].held;
    f->weather = context[0x9C4];
    f->weatherFor = context[0x9C5];
    for (n = 0; n < 2; n++) {
        const s32 s = n == 0 ? me : !me;
        const BattleTeam* team = sBattleTeams[s];
        const BattleMonRuntime* mon = sBattleActiveMons[s];
        f->reflect[n] = (team->sideScreens & SIDE_SCREEN_REFLECT) ? team->reflectTurns : 0;
        f->screen[n] = (team->sideScreens & SIDE_SCREEN_LIGHT_SCREEN) ? team->lightScreenTurns : 0;
        f->safeguard[n] = (team->sideScreens & SIDE_SCREEN_SAFEGUARD) ? team->safeguardTurns : 0;
        f->spikes[n] = (team->sideScreens & SIDE_SCREEN_SPIKES) != 0;
        f->future[n] = mon->unk_13[7] > 1 ? mon->unk_13[7] - 1 : 0;
        f->futureDamage[n] = mon->unk_30;
        for (row = 0; row < SLOTS; row++) {
            if (team->party[row].species < 1 || team->party[row].species > 251 || (n == 0 && row >= team->pickedCount)) break;
            Fighter(&f->mons[n][row], s, row);
            if (n == 1 && (f->mons[n][row].flags & DS_F_SEEN)) out++;
        }
        f->count[n] = (u8)row;
    }
    f->hidden = (u8)(sBattleTeams[!me]->pickedCount > out ? sBattleTeams[!me]->pickedCount - out : 0);
    f->on = 1;
    sFightAge = 0;
}

static void Sample(void) {
    s32 s, i;
    for (s = 0; s < 2; s++) {
        const BattleMonRuntime* mon = sBattleActiveMons[s];
        if (mon == NULL) return;
        sSeen[s].row = (s8)sBattleTeams[s]->activePartyIndex;
        for (i = 0; i < 7; i++) sSeen[s].stages[i] = (s8)(mon->statStages[i] - 7);
        sSeen[s].types[0] = mon->type1;
        sSeen[s].types[1] = mon->type2;
        sSeen[s].identified = (mon->subStatus1 & SUBSTATUS1_IDENTIFIED) != 0;
    }
}

void DiaulosDsCommandFrame(uint8_t side) {
    const s32 s = side & 1;
    s32 touch, want, slot;
    u8 phase;

    if (!DiaulosDsVisible() || !DiaulosDsPlayerCommands(s)) {
        return;
    }
    Sample();
    if (sBattleActiveMons[0] != NULL && sBattleActiveMons[1] != NULL && sSideSelectionStates[s].menuPhase < PHASE_CHOSEN) {
        SampleLocks(s, 1);
        Fight(s);
    }
    touch = DiaulosDsTakeTouch();
    if (touch == DS_STAY) {
        sOrder.touch = 0;
        DiaulosDsKoStay();
        return;
    }
    if (touch == DS_CHANGE) {
        if (DiaulosDsKoState() == DS_KO_ASK) BattleSelection_EnterSubMenu((u8)s, PHASE_PARTY);
        return;
    }
    if (touch != 0) {
        sOrder.touch = touch;
        sOrder.open = MENU_FRAMES;
        sOrder.age = 0;
    }
    if (sOrder.touch == 0) {
        return;
    }
    phase = sSideSelectionStates[s].menuPhase;
    want = sOrder.touch >= DS_SWITCH ? PHASE_PARTY : PHASE_FIGHT;
    slot = sOrder.touch == DS_PASS ? PassSlot(sBattleActiveMons[s])
                                   : sOrder.touch - (sOrder.touch >= DS_SWITCH ? DS_SWITCH : DS_MOVE);
    if (slot < 0) {
        sOrder.touch = 0;
        return;
    }
    if (++sOrder.age > GIVE_UP_FRAMES || phase == PHASE_QUIT || phase > PHASE_ERROR) {
        sOrder.touch = 0;
    } else if (phase == PHASE_ERROR) {
        BattleSelection_DismissChoiceError((u8)s);
    } else if (want == PHASE_FIGHT && DiaulosDsKoState() != DS_KO_NONE) {
        sOrder.touch = 0;
    } else if (phase == PHASE_COMMAND) {
        BattleSelection_EnterSubMenu((u8)s, (u8)want);
    } else if (phase < want || phase > want + 2) { // the other menu is open
        if (sSideSelectionStates[s].rootMenuKind == KIND_COMMAND) {
            BattleSelection_ReturnToMainMenu((u8)s, PHASE_COMMAND);
        } else {
            sOrder.touch = 0; // a fainted Pokémon's replacement: no moves to choose
        }
    } else if (sOrder.open > 0) {
        sOrder.open--;
    } else {
        sOrder.touch = 0;
        if (want == PHASE_FIGHT) {
            BattleSelection_HandleMoveChoice((u8)s, (u8)slot);
        } else {
            BattleSelection_HandlePartyChoice((u8)s, (u8)slot);
        }
    }
}

// Whether the damage follows the move's type. A power of 1 is worked out when the move is used.
static s32 FollowsType(u8 move, u8 power) {
    if (power == 0 || move == STRUGGLE || move == FUTURE_SIGHT || move == BEAT_UP || move == BIDE) return 0;
    return power > 1 || move == RETURN || move == FRUSTRATION || move == FLAIL || move == REVERSAL || move == MAGNITUDE ||
           move == PRESENT;
}

static void OrderScreen(DsView* out) {
    const Fragment12Selection* sel = D_81407BB8.sides[out->me].selections[0];
    const hu_side* mine = &out->battle.sides[out->me];
    s32 i, k;
    if (sel == NULL) return;
    out->pickCount = (u8)sel->count;
    out->levelLimit = sel->timer < 600 ? sel->timer : 0; // (600 stands for none)
    for (i = 0; i < mine->count; i++) {
        for (k = 0; k < HU_CARD_MOVES; k++) {
            const s32 move = mine->cards[i].moves[k];
            // (Dream Eater needs a sleeping target)
            if (move >= 1 && move <= 251 && move != DREAM_EATER) out->damaging[i][k] = FollowsType((u8)move, Move_GetPower((u8)move));
        }
    }
    for (k = 0; k < 2; k++) {
        const Fragment12Selection* side = D_81407BB8.sides[k].selections[0];
        for (i = 0; side != NULL && i < out->battle.sides[k].count && i < SLOTS; i++) {
            if (*(const u8*)&side->entries[i] != 0) DiaulosDsRate(&out->rated[k][i], &side->entries[i]);
        }
    }
    out->pad = (u8)sel->controller;
    out->pickState = sel->state == 2 ? DS_PICK_ORDER
                   : sel->state == 3 || sel->state == 5 ? DS_PICK_CONFIRM
                   : sel->state == 4 ? DS_PICK_LEVELS
                                     : DS_PICK_NONE;
    for (i = 0; i < 6; i++) {
        if (sel->order[i] >= 0 && sel->order[i] < HU_SIDE_MAX) out->order[(s32)sel->order[i]] = (u8)(i + 1);
    }
}

// Types times ten against the opponent, -1 where the game does not ask for them
static s32 Matchup(u8 move, u8 type, u8 power, const u8 foe[2], s32 identified) {
    s32 matchup;
    if (power == 0 || move == STRUGGLE || move == FUTURE_SIGHT || move == BEAT_UP || move == BIDE) return -1;
    matchup = Type_GetEffectiveness(type, foe[0], foe[1], identified);
    return FollowsType(move, power) || matchup == 0 ? matchup : -1; // (fixed damage: only an immunity counts)
}

static void Moves(DsView* out, const hu_card* card, const BattleMonRuntime* mon, const u8 foe[2], u8 foeSpecies,
                  s32 identified) {
    static u8 cached[4]; // (the description's move; the text is turned into UTF-8 once)
    static char text[4][DS_DESCRIPTION];
    s32 k;
    for (k = 0; k < 4; k++) {
        DsMove* m = &out->moves[k];
        const u8 move = (u8)card->moves[k];
        u8 type, power;
        m->matchup = -1;
        if (card->moves[k] < 1 || card->moves[k] > 251) continue;
        type = PortRule_MoveTypeOf(card->model_species, move);
        power = PortRule_PowerAgainst(Move_GetPower(move), move, foeSpecies);
        if (move == HIDDEN_POWER) {
            type = (u8)BattleDamage_CalcHiddenPowerType(mon->dvs);
            power = (u8)BattleDamage_CalcHiddenPowerPower(mon->dvs);
        }
        m->type = PortEnh_HuType(type);
        m->power = power;
        m->accuracy = (u8)((Move_GetAccuracy(move) * 100 + 127) / 255);
        if (foeSpecies != 0) m->matchup = (s16)Matchup(move, type, power, foe, identified);
        Port_TextToUtf8(Type_GetName(type), m->typeName, PORT_ENH_TEXT);
        if (cached[k] != move) {
            Port_TextToUtf8((const char*)BattleUi_GetCachedMoveDescription(move), text[k], DS_DESCRIPTION);
            cached[k] = text[k][0] != 0 ? move : 0;
        }
        memcpy(m->description, text[k], DS_DESCRIPTION);
    }
}

// How each own Pokémon does against the announced one: of that one only the species' types count
static void Advice(DsView* out) {
    const s32 s = out->me;
    const BattleTeam* team = sBattleTeams[s];
    const BattleMonRuntime* mon = sBattleActiveMons[s];
    const hu_side* mine = &out->battle.sides[s];
    const u8 foe[2] = { Pokemon_GetType1(out->koSpecies), Pokemon_GetType2(out->koSpecies) };
    s32 i, k;
    for (i = 0; i < mine->count; i++) {
        const s32 row = out->row[i];
        const BattleMon* card = &team->party[row];
        const s32 active = row == team->activePartyIndex;
        u8 types[2];
        out->advice[i].attack = -1;
        if (row >= team->pickedCount || card->species == 0) continue;
        types[0] = active ? mon->type1 : Pokemon_GetType1(card->species);
        types[1] = active ? mon->type2 : Pokemon_GetType2(card->species);
        for (k = 0; k < 4; k++) {
            const u8 move = active ? mon->moves[k] : card->moves[k];
            u8 type;
            s32 tenths;
            if (move < 1 || move > 251 || move == DREAM_EATER || ((active ? mon->pp[k] : card->pp[k]) & 0x3F) == 0) continue;
            type = PortRule_MoveTypeOf(active ? mon->species : card->species, move);
            if (move == HIDDEN_POWER) type = (u8)BattleDamage_CalcHiddenPowerType(active ? mon->dvs : card->dvs);
            else if (!FollowsType(move, Move_GetPower(move))) continue;
            tenths = Type_GetEffectiveness(type, foe[0], foe[1], 0);
            if (tenths <= out->advice[i].attack) continue;
            out->advice[i].attack = (s16)tenths;
            out->advice[i].type = PortEnh_HuType(type);
            Port_TextToUtf8((const char*)Move_GetName(move), out->advice[i].move, PORT_ENH_TEXT);
        }
        for (k = 0; k < 2; k++) {
            const s32 tenths = Type_GetEffectiveness(foe[k], types[0], types[1], 0);
            if (tenths > out->advice[i].defense) out->advice[i].defense = (s16)tenths;
        }
    }
}

static void Battle(DsView* out, s32 shownRow, s32 foeRow) {
    const s32 s = out->me;
    const BattleTeam* team = sBattleTeams[s];
    const BattleMonRuntime* mon = sBattleActiveMons[s];
    const hu_side* mine = &out->battle.sides[s];
    const hu_side* foes = &out->battle.sides[!s];
    const s32 seen = foeRow >= 0 && sSeen[!s].row == foeRow; // (and not a Pokémon that has just come in)
    u8 foe[2] = { 0, 0 }, foeSpecies = 0;
    s32 i, k;
    if (team == NULL || mon == NULL) return;
    if (shownRow >= 0 && sSeen[s].row == shownRow) memcpy(out->stages[s], sSeen[s].stages, 7);
    if (seen) memcpy(out->stages[!s], sSeen[!s].stages, 7);
    for (i = 0; i < mine->count; i++) {
        const s32 row = out->row[i];
        out->canSwitch[i] = row < team->pickedCount && row != shownRow && mine->cards[i].hp > 0;
    }
    if (shownRow >= 0 && sSeen[s].row == shownRow) {
        memcpy(out->blocked, sSeen[s].blocked, sizeof out->blocked);
        out->lock = sSeen[s].lock;
        out->held = sSeen[s].held;
        for (i = 0; i < mine->count && (out->held || (out->lock != 0 && out->lock < DS_LOCK_BIDE)); i++) out->canSwitch[i] = 0;
    }
    if (shownRow >= 0 && shownRow < 6) {
        // While a switch plays out the engine's Pokémon is already the next one: then the party's own record counts
        const s32 same = team->activePartyIndex == shownRow;
        for (k = 0; k < 4; k++) {
            out->pp[k] = (same ? mon->pp[k] : ((const u8*)&team->party[shownRow])[0x18 + k]) & 0x3F;
            out->canUse[k] = out->lock == DS_LOCK_NONE && out->pp[k] != 0 && !out->blocked[k];
        }
    }
    for (i = 0; i < foes->count; i++) {
        const hu_card* c = &foes->cards[i];
        if (foeRow < 0 || !(c->flags & HU_CARD_F_ACTIVE)) continue;
        foeSpecies = c->model_species;
        foe[0] = seen ? sSeen[!s].types[0] : Pokemon_GetType1(foeSpecies); // (Conversion and the like change them)
        foe[1] = seen ? sSeen[!s].types[1] : Pokemon_GetType2(foeSpecies);
        for (k = 0; k < 2 && (k == 0 || foe[1] != foe[0]); k++) {
            out->foeTypeIds[k] = PortEnh_HuType(foe[k]);
            Port_TextToUtf8(Type_GetName(foe[k]), out->foeTypes[k], PORT_ENH_TEXT);
        }
        break;
    }
    for (i = 0; i < mine->count; i++) {
        if (!(mine->cards[i].flags & HU_CARD_F_ACTIVE)) continue;
        Moves(out, &mine->cards[i], mon, foe, foeSpecies, seen && sSeen[!s].identified);
        break;
    }
}

void DiaulosDsPublish(const PortEnhBattleView* view, const int8_t rows[2][6], const int32_t shownRow[2]) {
    static DsView out;
    s32 i;
    if (!DiaulosDsVisible() || view->viewer < 0 || view->viewer > 1) {
        return; // (two human players: their picks and moves are not for one shared screen)
    }
    memset(&out, 0, sizeof(out));
    out.battle = *view;
    out.me = view->viewer;
    for (i = 0; i < HU_SIDE_MAX && i < 6; i++) out.row[i] = (u8)rows[out.me][i];
    for (i = 0; i < 12; i++) {
        const s32 s = i / 6, card = i % 6, row = rows[s][card];
        if (card >= view->sides[s].count || row < 0 || row >= SLOTS) continue;
        sKnown[s][row].sentOut = (view->sides[s].cards[card].flags & HU_CARD_F_SENT_OUT) != 0;
        sKnown[s][row].gender = view->gender[s][card];
    }
    DiaulosDsLanguage(Port_TextLanguageCode()); // (the Options' Language row can change it while the game runs)
    if (view->orderSelect) {
        sSeen[0].row = sSeen[1].row = -1; // a new battle
        OrderScreen(&out);
    } else {
        Battle(&out, shownRow[out.me], shownRow[!out.me]);
        if (sFightAge < 4) { // (the next picture fills it again as long as the menu is open)
            sFightAge++;
            out.fight = sFight;
        }
        out.ko = (u8)DiaulosDsKoState();
        out.koSpecies = out.ko != DS_KO_NONE ? (u8)DiaulosDsKoNext() : 0;
        if (out.koSpecies != 0) {
            Port_TextToUtf8(Species_GetName(out.koSpecies), out.koName, PORT_ENH_TEXT);
            Advice(&out);
        }
    }
    DiaulosDsSetView(&out);
}
