// Switch after a KO: when the COM has to replace a fainted Pokémon, the player may switch for free first. The question
// is the game's own command bar while the COM's choice is already made: BATTLE stays in, POKéMON opens the party, and
// the match timers stand still. The switch itself is the engine's normal one, played after the COM's Pokémon came in.
//
// The engine's thread asks for the choices (BattleThread_RequestTurnChoices) and waits; the game's thread runs the
// menus (Battle_UpdatePhase). Only one of the two runs at a time.
#include <string.h>

#include "global.h"
#include "controller.h"
#include "4C2E0.h"
#include "fragments/battle_engine/fragment79.h"

#include "DiaulosPort.h"
#include "ds/ko.h"
#include "ds/panel.h"
#include "replay_steer.h"

extern s32 sBattleTimeLimitReached, sBattleTurnTimerExpired;
extern void Audio_PlayCue(s32);

// sSideSelectionStates[side].rootMenuKind and .menuPhase
#define KIND_COMMAND 1
#define KIND_FORCED_SWITCH 5
#define KIND_NO_CHOICE 12
#define PHASE_COMMAND 1
#define PHASE_PARTY 5 // to 7
#define PHASE_QUIT 8
#define PHASE_ERROR 9
#define PHASE_DONE 11 // and up
#define BATTLE_COMMAND 1 // sBattlePhase
#define COMMAND_SWITCH 4 // selectedCommand: 4 to 9 send in a party member

enum { KO_NONE, KO_WAIT, KO_ASK };
static struct {
    s8 side;    // the player's
    u8 step;
    u8 leave;   // stay in, once the open menus are closed
    u8 command; // a replay's recorded switch
} sKo;

s32 DiaulosDsPlayerCommands(s32 s) {
    if (sBattleContext == NULL || sBattleTeams[s] == NULL || sBattleTeams[!s] == NULL || sBattleActiveMons[s] == NULL) {
        return 0;
    }
    if (sBattleDemoMode[0] != 0 || ((u8*)sBattleContext)[0x9C2] == 2) {
        return 0; // the title's demo battle, or a replay
    }
    return sBattleTeams[s]->comProfileId == 0 && sBattleTeams[!s]->comProfileId != 0 && sBattleTeams[s]->trainerType == 1;
}

static s32 CanSend(s32 s, s32 slot) {
    const BattleTeam* team = sBattleTeams[s];
    return slot >= 0 && slot < team->pickedCount && slot != team->activePartyIndex && team->party[slot].species != 0 &&
           team->party[slot].hp > 0;
}

static s32 HasReserve(s32 s) {
    s32 i;
    for (i = 0; i < sBattleTeams[s]->pickedCount; i++) {
        if (CanSend(s, i)) return 1;
    }
    return 0;
}

static void Bar(s32 s, s32 command) {
    s32 widget;
    for (widget = 4; widget <= 6; widget++) BattleHud_SendWidgetCommand((u8)widget, (u8)s, 0, (u8)command, 0);
    for (widget = 4; widget <= 6; widget++) BattleHud_SendWidgetCommand((u8)widget, (u8)s, 0, 4, 4);
}

void DiaulosDsRequestChoices(uint8_t kind0, uint8_t kind1, uint8_t midTurn) {
    const s32 s = kind0 == KIND_NO_CHOICE && kind1 == KIND_FORCED_SWITCH ? 0
                : kind1 == KIND_NO_CHOICE && kind0 == KIND_FORCED_SWITCH ? 1 : -1;
    memset(&sKo, 0, sizeof(sKo));
    if (!midTurn && kind0 == KIND_NO_CHOICE && kind1 != KIND_FORCED_SWITCH) DiaulosDsNoChoice(0);
    if (!midTurn && kind1 == KIND_NO_CHOICE && kind0 != KIND_FORCED_SWITCH) DiaulosDsNoChoice(1);
    if (s < 0 || midTurn || sBattleTeams[s]->trainerType != 1 || !HasReserve(s)) {
        return;
    }
    sKo.side = (s8)s;
    if (((u8*)sBattleContext)[0x9C2] == 2) {
        // A side without a choice has no entry in a recording (0xF), so one is a switch that was made here
        if (Port_ReplaySteer_Commands() <= 0 && sBattleSelectionCount < 0x67) {
            const s32 command = BattleReplay_ReadChoice((u8)s);
            if (CanSend(s, command - COMMAND_SWITCH)) sKo.command = (u8)command;
        }
    } else if (DiaulosDsKoSwitchOn() && DiaulosDsPlayerCommands(s)) {
        sKo.step = KO_WAIT;
    }
}

int DiaulosDsKoAsking(void) {
    return sKo.step == KO_ASK && sBattlePhase == BATTLE_COMMAND && sSideSelectionStates[sKo.side].menuPhase < PHASE_DONE;
}

static void Stay(s32 s) {
    Bar(s, 11);
    Audio_PlayCue(2);
    sSideSelectionStates[s].menuPhase = KIND_NO_CHOICE;
    sSideSelectionStates[s].rootMenuKind = KIND_NO_CHOICE;
    sSideSelectionStates[s].uiReady = 0; // (until the bar is gone, as BattleSelection_ConfirmChoice does)
    sKo.step = KO_NONE;
}

void DiaulosDsKoFrame(void) {
    const s32 s = sKo.side;
    if (sKo.step == KO_WAIT && sSideSelectionStates[!s].menuPhase >= PHASE_DONE) {
        if (sBattleTimeLimitReached) {
            sKo.step = KO_NONE;
            return;
        }
        sKo.step = KO_ASK;
        sBattleTurnTimerExpired = 0;
        sSideSelectionStates[s].rootMenuKind = KIND_COMMAND;
        sSideSelectionStates[s].menuPhase = PHASE_COMMAND;
        // the menu's CANCEL and CHECK buttons where the command bar's menus have them (BattleSelection_CancelConfirmedChoice)
        BattleHud_SendWidgetCommand(7, (u8)s, 0, 1, 0);
        BattleHud_SendWidgetCommand(8, (u8)s, 0, 1, 0);
        BattleHud_SendWidgetCommand(7, (u8)s, 0, 15, 0);
        BattleHud_SendWidgetCommand(8, (u8)s, 0, 15, 0);
        Bar(s, 10);
    }
    if (DiaulosDsKoAsking() && sSideSelectionStates[s].menuPhase == PHASE_COMMAND && !sKo.leave) {
        char name[PORT_ENH_TEXT] = "";
        const s32 next = DiaulosDsKoNext();
        if (next != 0) Port_TextToUtf8(Species_GetName((u8)next), name, sizeof(name));
        DiaulosDsKoNotice(name);
    }
}

int DiaulosDsKoInput(uint8_t side) {
    const s32 s = side & 1;
    const u8 phase = sSideSelectionStates[s].menuPhase;
    const ControllerState* pad;
    if (s != sKo.side || !DiaulosDsKoAsking()) return 0;
    if (sKo.leave || (phase > PHASE_COMMAND && phase < PHASE_PARTY)) {
        if (phase == PHASE_COMMAND) Stay(s);
        else if (phase < PHASE_QUIT) BattleSelection_ReturnToMainMenu((u8)s, PHASE_COMMAND);
        else if (phase == PHASE_QUIT) BattleSelection_CloseQuitDialog((u8)s);
        else if (phase == PHASE_ERROR) BattleSelection_DismissChoiceError((u8)s);
        return 1;
    }
    pad = sSideSelectionStates[s].inputs[sSideSelectionStates[s].activeTrainer];
    if (phase == PHASE_COMMAND && pad != NULL && (pad->buttonsPressed & BTN_A)) {
        Stay(s);
        return 1;
    }
    return 0;
}

void DiaulosDsKoStay(void) {
    if (DiaulosDsKoAsking()) sKo.leave = 1;
}

int DiaulosDsKoState(void) {
    if (!DiaulosDsKoAsking() || sKo.leave) return DS_KO_NONE;
    return sSideSelectionStates[sKo.side].menuPhase == PHASE_COMMAND ? DS_KO_ASK : DS_KO_PARTY;
}

int DiaulosDsKoNext(void) {
    const BattleTeam* foe;
    s32 slot;
    if (!DiaulosDsKoNextOn() || !DiaulosDsKoAsking()) return 0;
    foe = sBattleTeams[!sKo.side];
    slot = foe->selectedCommand - COMMAND_SWITCH;
    return slot >= 0 && slot < foe->pickedCount ? foe->party[slot].species : 0;
}

void DiaulosDsKoSwitch(uint8_t side) {
    s32 command = 0;
    if (side != sKo.side) return;
    if (sKo.step == KO_ASK) command = sBattleTeams[side]->selectedCommand;
    else if (sKo.command != 0) command = sKo.command;
    memset(&sKo, 0, sizeof(sKo));
    if (command == 0 || !CanSend(side, command - COMMAND_SWITCH)) return;
    sBattleTeams[side]->selectedCommand = (u8)command;
    BattleSnapshot_FlushAndWait(); // the opponent's Pokémon comes in first
    // Battle_ExecuteManualSwitch without its mark for Pursuit: this is no turn
    Battle_QueueHpLossFeedback(side);
    Battle_RefreshSideAfterSwitch(side);
    if (sBattleActivePartyMons[side]->hp == 0) Battle_ResolveOpponentFaint((u8)(1 - side)); // (Spikes)
}
