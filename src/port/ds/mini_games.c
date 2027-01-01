// Diaulos DS: the running mini-game for the lower screen (docs/DIAULOS_DS.md, MiniGames.java). Reads each game's own
// state once a picture, so the games themselves stay upstream's. The state numbers are the cases of each game's update
// function; offsets below the N64 size of a block are the decomp's own. Compiled with the game code.
#include "global.h"
#include <string.h>

#include "72C30.h"
#include "dp_intro.h"
#include "ds/panel.h"
#include "fragments/cleffa_game/fragment59.h"
#include "fragments/delibird_game/fragment60.h"
#include "fragments/donphan_game/fragment52.h"
#include "fragments/eevee_game/fragment61.h"
#include "fragments/golbat_game/fragment49.h"
#include "fragments/mrmime_game/fragment51.h"
#include "fragments/togepi_game/fragment55.h"

extern int Port_TextToUtf8(const char* text, char* out, int size);
extern const char* gPortLastFragmentName;
extern unk_D_801291E0 D_801291E0;

// Declared as bytes: only numbers are read, and their own headers do not go together
extern u8 D_8600DE30[], D_8600E110[];                  // Hitmontop
extern u8 D_8650C5E0[], D_86511698[];                  // Scyther
extern u8* D_8620E198;                                 // Furret
extern Fragment51PlayerRecord D_863072F8[4];           // Mr. Mime
extern u8 gPichu54Game[], D_8660A990[];                // Pichu
extern s32 D_86606720;
extern s32 D_8670BB48;                                 // Togepi
extern u8 gF56State[], D_8682EE18[];                   // Chansey
extern s32 D_86807C48;
extern s32 D_86A0F8E4;                                 // Delibird
extern u8 D_86B17A78[];                                // Eevee

#define S32(base, offset) (*(const s32*)((const u8*)(base) + (offset)))
#define F32(base, offset) (*(const f32*)((const u8*)(base) + (offset)))
#define F64(base, offset) (*(const f64*)((const u8*)(base) + (offset)))

#define HELP DS_MINI_HELP
#define COUNTDOWN DS_MINI_COUNTDOWN
#define PLAY DS_MINI_PLAY
#define RESULT DS_MINI_RESULT
#define COUNT(array) ((s32)(sizeof(array) / sizeof((array)[0])))
#define NONE -1 // a fade, or the game is being left

// Golbat, Furret, Mr. Mime and Donphan number their states alike: 1 help, 3 countdown, 4 play, 5 result, 6 menu
static s32 Common(s32 state) {
    static const s8 phases[] = { NONE, HELP, HELP, COUNTDOWN, PLAY, RESULT, RESULT };
    return state >= 0 && state < COUNT(phases) ? phases[state] : NONE;
}

// Whole seconds as the games draw them, rounded up
static s32 Seconds(s32 ticks, s32 second) { return second > 0 && ticks > 0 ? (ticks + second - 1) / second : 0; }

// Fills in phase, seconds and the four scores of `game`; false without a picture of it
static s32 Read(s32 game, DsMiniGame* now) {
    const s32 second = Display_GetRefreshRate() >> 1;
    s32 i, state;

    now->seconds = -1;
    switch (game) {
        case DS_MINI_GOLBAT: // hearts
            if (D_8610AD20 == NULL) return FALSE;
            now->phase = Common(D_8610AD20->state);
            for (i = 0; i < 4; i++) now->score[i] = D_8610AD20->entries[i].score;
            break;
        case DS_MINI_HITMONTOP: // ring-outs
            state = S32(D_8600E110, 0x7518);
            now->phase = state <= 1 ? HELP : state == 2 ? COUNTDOWN : state == 3 ? PLAY : state <= 5 ? RESULT : NONE;
            now->seconds = (s32)((f64)S32(D_8600DE30, 0x20C) - F64(D_8600E110, 0x6888));
            for (i = 0; i < 4; i++) now->score[i] = S32(D_8600E110, i * 0x1998 + 0x1814);
            break;
        case DS_MINI_SCYTHER: // points
            state = S32(D_8650C5E0, 0xC);
            now->phase = state == 4 || state == 5 ? HELP : state == 6 ? COUNTDOWN : state == 1 ? PLAY :
                         state == 8 || state == 9 ? RESULT : NONE;
            for (i = 0; i < 4; i++) now->score[i] = S32(D_86511698, i * 0x98 + 0x18);
            break;
        case DS_MINI_FURRET: // points
            if (D_8620E198 == NULL) return FALSE;
            now->phase = Common(S32(D_8620E198, 0xE8));
            now->seconds = Seconds(S32(D_8620E198, 0x73BAC), second);
            for (i = 0; i < 4; i++) now->score[i] = S32(D_8620E198, 0x73BC0 + i * 0x18);
            break;
        case DS_MINI_MR_MIME: // points
            if (D_863075D8 == NULL) return FALSE;
            now->phase = Common(S32(D_863075D8, 0));
            now->seconds = Seconds(S32(D_863075D8, 0x8F30), second);
            for (i = 0; i < 4; i++) now->score[i] = D_863072F8[i].score;
            break;
        case DS_MINI_PICHU: // percent of a full charge
            state = S32(gPichu54Game, 4);
            now->phase = state == 4 || state == 5 || state == 11 || state == 12 ? HELP : state == 10 ? COUNTDOWN :
                         state == 1 ? PLAY : state == 7 || state == 8 ? RESULT : NONE;
            for (i = 0; i < 4; i++) {
                now->score[i] = D_86606720 > 0 ? S32(D_8660A990, i * 0x58 + 0xC) * 100 / D_86606720 : 0;
            }
            break;
        case DS_MINI_DONPHAN: // laps
            if (D_86416C00 == NULL) return FALSE;
            now->phase = Common(D_86416C00->state);
            for (i = 0; i < 4; i++) now->score[i] = DS_MINI_LAPS - S32(D_86416C00->records[i], 0xC); // (counted down)
            break;
        case DS_MINI_CLEFFA: // points
            if (D_8691AD58 == NULL) return FALSE;
            state = D_8691AD58->state;
            now->phase = state == 1 || state == 2 ? HELP : state == 3 ? COUNTDOWN : state >= 4 && state <= 8 ? PLAY :
                         state == 9 || state == 10 ? RESULT : NONE;
            for (i = 0; i < 4; i++) now->score[i] = S32(D_8691A2A0, 0x28 + i * 4);
            break;
        case DS_MINI_TOGEPI: // percent of the way
            state = D_8670BB48;
            now->phase = state == 4 || state == 10 ? HELP : state == 5 || state == 13 ? COUNTDOWN : state == 1 ? PLAY :
                         state == 7 || state == 8 || state == 14 ? RESULT : NONE;
            for (i = 0; i < 4; i++) now->score[i] = (s32)F32(D_86728408, i * sizeof(State86703DF4) + 0x10);
            break;
        case DS_MINI_DELIBIRD: // points; the game adds them up on the screen at the end
            if (D_86A46548 == NULL) return FALSE;
            state = D_86A46548->state;
            now->phase = state == 1 || state == 2 ? HELP : state == 3 ? COUNTDOWN : state == 4 ? PLAY :
                         state >= 5 && state <= 7 ? RESULT : NONE;
            now->seconds = Seconds(D_86A443F0.unk_0000, D_86A0F8E4);
            for (i = 0; i < 4; i++) now->score[i] = D_86A443F0.unk_00B4[i];
            break;
        case DS_MINI_CHANSEY: // eggs
            state = S32(gF56State, 0);
            now->phase = state == 3 || state == 4 ? HELP : state == 5 ? COUNTDOWN : state == 1 || state == 2 ? PLAY :
                         state == 6 || state == 7 ? RESULT : NONE;
            now->seconds = D_86807C48 > 0 ? D_86807C48 : 0;
            for (i = 0; i < 4; i++) now->score[i] = S32(D_8682EE18, i * 0x124 + 0x14);
            break;
        case DS_MINI_EEVEE: // points; added up at the end as in Delibird's game
            if (D_86B181C0 == NULL) return FALSE;
            state = D_86B181C0->state;
            now->phase = state == 1 || state == 2 ? HELP : state == 3 ? COUNTDOWN : state >= 4 && state <= 7 ? PLAY :
                         state >= 8 && state <= 11 ? RESULT : NONE;
            for (i = 0; i < 4; i++) now->score[i] = S32(D_86B17A78, 0x17C + i * 4);
            break;
        default: return FALSE;
    }
    for (i = 0; i < 4; i++) {
        if (now->score[i] < 0) now->score[i] = 0;
    }
    return now->phase != NONE;
}

// The game whose fragment was loaded last: the Park loads the shared ones first and then runs the game's
static s32 Running(void) {
    static const struct {
        char name[3];
        u8 game;
    } games[] = { { "47", DS_MINI_HITMONTOP }, { "49", DS_MINI_GOLBAT }, { "50", DS_MINI_FURRET }, { "51", DS_MINI_MR_MIME },
                  { "52", DS_MINI_DONPHAN }, { "53", DS_MINI_SCYTHER }, { "54", DS_MINI_PICHU }, { "55", DS_MINI_TOGEPI },
                  { "56", DS_MINI_CHANSEY }, { "59", DS_MINI_CLEFFA }, { "60", DS_MINI_DELIBIRD }, { "61", DS_MINI_EEVEE } };
    s32 i;

    if (gPortLastFragmentName == NULL || strncmp(gPortLastFragmentName, "fragment", 8) != 0) return 0;
    for (i = 0; i < COUNT(games); i++) {
        if (strcmp(gPortLastFragmentName + 8, games[i].name) == 0) return games[i].game;
    }
    return 0;
}

// The games' names in text file 0x39, in the order of DS_MINI_*, and in file 0x32 their instructions and what the
// stick or the + Control Pad and the buttons do, as their instruction pages show them (MiniText.keys names the keys)
#define TEXT_NAMES 0x39
#define TEXT_NAME_FIRST 617
#define TEXT_HELP 0x32
static void Texts(s32 game) {
    static const struct {
        u8 help, actions[DS_MINI_ACTIONS]; // 0: none
    } entries[] = { { 0, { 13, 14 } }, { 9, { 27, 28 } }, { 8, { 26 } },     { 1, { 15, 16 } },
                    { 10, { 29, 30 } }, { 2, { 17, 18 } }, { 6, { 23, 24 } }, { 4, { 21 } },
                    { 3, { 19 } },      { 7, { 25 } },     { 11, { 31, 32 } }, { 5, { 22, 20 } } };
    static DsMiniTexts texts;
    s32 i;

    memset(&texts, 0, sizeof(texts));
    Port_TextToUtf8(Text_GetString(TEXT_NAMES, TEXT_NAME_FIRST + game - 1), texts.title, sizeof(texts.title));
    Port_TextToUtf8(Text_GetString(TEXT_HELP, entries[game - 1].help), texts.help, sizeof(texts.help));
    for (i = 0; i < DS_MINI_ACTIONS; i++) {
        const s32 entry = entries[game - 1].actions[i];
        if (entry != 0) Port_TextToUtf8(Text_GetString(TEXT_HELP, entry), texts.actions[i], sizeof(texts.actions[i]));
    }
    DiaulosDsSetMiniTexts(&texts);
}

void DiaulosDsMiniFrame(void) {
    enum { TOURNAMENT = 1, DEMO = 4 }; // unk_2180
    DsMiniGame now;
    s32 i;

    memset(&now, 0, sizeof(now));
    now.game = Running();
    if (now.game == 0 || D_801291E0.unk_2180 == DEMO || !Read(now.game, &now)) return;
    if (now.phase != PLAY) now.seconds = -1;
    now.paused = func_87F00930() == 1; // (the pause menu)
    now.tournament = D_801291E0.unk_2180 == TOURNAMENT;
    now.goal = S32(&D_801291E0, 0x2188);
    now.level = (s8)D_801291E0.unk_2181;
    for (i = 0; i < 4; i++) {
        now.human[i] = (D_801291E0.unk_2182 >> i) & 1;
        now.wins[i] = MG_SESSION_PLAYER(&D_801291E0, i)->score;
    }
    DiaulosDsMiniJudge(&now); // also counts while nobody looks at the lower screen
    if (!DiaulosDsVisible()) return;
    if (DiaulosDsMiniStarts(now.game)) Texts(now.game);
    DiaulosDsSetMini(&now);
}
