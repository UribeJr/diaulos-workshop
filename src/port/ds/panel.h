// Diaulos DS: the lower screen (docs/DIAULOS_DS.md). The upstream files call only the functions of this header, and
// away from Android each of them is empty, so the desktop builds stay upstream's.
#ifndef DIAULOS_DS_PANEL_H
#define DIAULOS_DS_PANEL_H

#include <stdint.h>

#include "enhancements/enhancements.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __ANDROID__

// Kept in line with PanelOptions.java
enum { DS_FOE = 1, DS_ANIMATE = 2, DS_DETAILS = 4, DS_MATCHUP = 8, DS_STAGES = 16, DS_DEX = 32, DS_TOOLS = 64, DS_TEAM = 128,
       DS_BUILD = 256, DS_ADVICE = 512, // (DS_ADVICE only together with DS_BUILD,
       DS_CREATE = 1024,                   // and DS_CREATE with DS_ADVICE)
       DS_BATTLE = 2048,                   // the advice during a battle (gDS.BattleAdvice)
       DS_TOUCH = 4096 };                  // the controller has a tab (gDS.Touch)
// Switch after a KO: nothing asked, the question, the party opened from it
enum { DS_KO_NONE, DS_KO_ASK, DS_KO_PARTY };
// DsView.pickState: what the battle order screen waits for
enum { DS_PICK_NONE, DS_PICK_ORDER, DS_PICK_CONFIRM, DS_PICK_LEVELS };
// What a touch asks for (BattlePanel.java sends these numbers)
enum { DS_MOVE = 10, DS_PASS = 14, DS_SWITCH = 20, DS_STAY = 26, DS_CHANGE = 27, DS_PICK = 30, DS_TAKE_BACK = 36, DS_ACCEPT = 37, DS_REFUSE = 38 };

// DsView.lock: why no move can be chosen. Up to DS_LOCK_HOLDS the game shows no menu; from DS_LOCK_BIDE on it does, and
// DS_PASS goes on with whatever happens then. Kept in line with BattleHints.java
enum { DS_LOCK_NONE, DS_LOCK_RECHARGE, DS_LOCK_GOES_ON, DS_LOCK_CHARGED, DS_LOCK_HOLDS, DS_LOCK_BIDE, DS_LOCK_HELD,
       DS_LOCK_ENCORE, DS_LOCK_NO_MOVES };

// A move of the player's Pokémon that is out, for its card and the page a long press opens
#define DS_DESCRIPTION 480 // (the game's 121 characters, up to three bytes each)
typedef struct DsMove {
    uint8_t type;      // hu_type; Hidden Power's own
    uint8_t power;     // 0 none, 1 it varies
    uint8_t accuracy;  // in percent, 0 none
    int16_t matchup;   // times ten against the opponent that is out, -1 if types do not matter
    char typeName[PORT_ENH_TEXT];
    char description[DS_DESCRIPTION];
} DsMove;

// What the battle calculation (Duel.java) needs of a move and of a Pokémon. Its columns are the order of the fields.
typedef struct DsRatedMove {
    int16_t type;     // hu_type
    int16_t power;    // -1 the user's level as damage, below that fixed damage
    int16_t accuracy; // of 255
    int16_t physical;
    int16_t effect;   // the game's effect number
    int16_t chance;   // of 255
    int16_t number;   // 0 none
} DsRatedMove;
typedef struct DsRated {
    uint8_t species, level, item;
    uint16_t stats[6]; // HP, Attack, Defense, Speed, Special Attack, Special Defense
    DsRatedMove moves[4];
} DsRated;

// The battle as it stands while the player chooses, for the advice (BattleHints.java, Duel.Position)
enum { DS_F_CONFUSED = 1, DS_F_SEEDED = 2, DS_F_RECHARGING = 4, DS_F_CURSED = 8, DS_F_NIGHTMARE = 16, DS_F_IN_LOVE = 32,
       DS_F_FOCUSED = 64, DS_F_CURLED = 128, DS_F_AIMED_AT = 256, DS_F_TRAPPED = 512, DS_F_OUT = 1024, DS_F_SEEN = 2048 };
typedef struct DsFighter {
    DsRated rated;                   // of the one that is out: its moves and stats now (Mimic, Transform)
    uint8_t types[2];                // hu_type
    uint8_t status;                  // hu_status
    uint8_t poison;                  // Toxic's next damage in sixteenths
    uint16_t hp, substitute;
    uint8_t pp[4];
    int8_t stages[7];
    uint8_t last, disabled, encored, charging, locked; // places of moves, from 1; 0 none
    uint8_t count, protects, perish; // as in Duel.Now
    uint8_t gender;                  // 0 genderless, 1 male, 2 female
    uint16_t flags;                  // DS_F_*
} DsFighter;
typedef struct DsFight {
    uint8_t on, replacing, passing, held;
    uint8_t weather, weatherFor;     // 1 rain, 2 sun, 3 sandstorm
    uint8_t hidden;                  // how many of the opponent's were brought and not seen yet
    uint8_t count[2];                // the player's side first, here and below
    uint8_t reflect[2], screen[2], safeguard[2], spikes[2], future[2];
    uint16_t futureDamage[2];
    DsFighter mons[2][6];
} DsFight;

// What the lower screen shows besides the summary bars' view, filled on the game's thread (battle.c)
typedef struct DsView {
    PortEnhBattleView battle;
    int32_t me;                      // the player's side
    uint8_t pickState;               // DS_PICK_*
    uint8_t pad;                     // the controller that picks
    uint8_t row[HU_SIDE_MAX];        // the player's cards: the party row in battle, or the order screen's entry
    uint8_t canSwitch[HU_SIDE_MAX];  // that card may be sent in
    uint8_t order[HU_SIDE_MAX];      // the order screen: picked as number 1 to 6, 0 not picked
    uint8_t pp[4], canUse[4];        // the moves of the player's Pokémon that is out
    uint8_t blocked[4];              // Disable, or Encore on another move
    uint8_t lock;                    // DS_LOCK_*
    uint8_t held;                    // it cannot be switched out (Mean Look, Wrap and the like)
    char foeTypes[2][PORT_ENH_TEXT]; // the second one is "" with a single type
    uint8_t foeTypeIds[2];           // hu_type
    DsMove moves[4];
    uint8_t pickCount;               // the order screen: how many to pick
    uint16_t levelLimit;             // and what their levels may add up to, 0 no limit
    uint8_t damaging[HU_SIDE_MAX][HU_CARD_MOVES]; // and each own move whose damage follows its type
    DsRated rated[2][HU_SIDE_MAX];   // and both sides for the suggested three, by card
    uint8_t ko;                      // DS_KO_*
    uint8_t koSpecies;               // the opponent's next Pokémon, 0 if it is not to be told
    char koName[PORT_ENH_TEXT];
    struct {
        int16_t attack;              // times ten: the own card's best move against it, -1 without one
        int16_t defense;             // and its own types against the card
        uint8_t type;                // the move's hu_type
        char move[PORT_ENH_TEXT];
    } advice[HU_SIDE_MAX];
    int8_t stages[2][7];             // -6 to 6: Attack, Defense, Speed, the Specials, accuracy, evasion
    DsFight fight;                   // with DS_BATTLE, while the player chooses
} DsView;

// The Pokédex (catalog.c)
#define DS_SPECIES 251
#define DS_TYPES 18 // (by hu_type; Fairy is the last one and only there under battle rules that have it)
typedef struct DsCatalog {
    char names[DS_SPECIES + 1][PORT_ENH_TEXT];
    uint8_t types[DS_SPECIES + 1][2];
    uint8_t stats[DS_SPECIES + 1][6]; // HP, Attack, Defense, Speed, Special Attack, Special Defense
    uint8_t chart[DS_TYPES][DS_TYPES]; // attacker, defender, times ten
    uint8_t typeCount;
} DsCatalog;

// Picking and registering the six (team_entry.c, team_link.cpp, TeamPick.java)
enum { DS_TEAM_MONS = 982, DS_TEAM_MOVES = 252, DS_TEAM_TRAINERS = 12 };
typedef struct DsTeamMon {
    char name[PORT_ENH_TEXT];       // the nickname, "" for a rental
    uint8_t source;                 // 0 the party, 1.. the boxes, DsTeamPool.rentals, then the created ones
    DsRated rated;
} DsTeamMon;
typedef struct DsTeamPool {
    DsTeamMon mons[DS_TEAM_MONS];
    char items[251][PORT_ENH_TEXT]; // permitted held items by ID
    char moves[DS_TEAM_MOVES][PORT_ENH_TEXT]; // the names, by number
    DsRated foes[DS_TEAM_TRAINERS][6];
    char title[PORT_ENH_TEXT], room[PORT_ENH_TEXT];
    int count, trainers, rentals;
    int round2, minLevel, maxLevel;
    int levelCap;                   // for three in battle, 0 none
    int unique;                     // 1 one of each species, 0 the same Pokemon only once, -1 anything
    int registering;
    int castle;                     // the opponents rise to the level of the player's highest Pokémon
    int advice;                     // gDS.Advice: suggest a team
    int create;                     // gDS.Create: created Pokémon, source rentals + 1
} DsTeamPool;
enum { DS_TEAM_BUSY, DS_TEAM_READY, DS_TEAM_CONFIRM, DS_TEAM_LEVELS, DS_TEAM_NOTICE, DS_TEAM_REVIEW };
typedef struct DsTeamState {
    int screen;                     // DS_TEAM_* above
    int canEnter;
    int team[6];                    // entries of the pool, -1 empty, -2 another Pokemon
} DsTeamState;
enum { DS_TEAM_ADD = 1, DS_TEAM_REMOVE, DS_TEAM_ENTER, DS_TEAM_TAKE, DS_TEAM_BUTTON };
struct Fragment14State;

// The mini-games (mini_games.c, mini.cpp, MiniGames.java): the order of their names in the game's text, from 1
enum { DS_MINI_GOLBAT = 1, DS_MINI_HITMONTOP, DS_MINI_SCYTHER, DS_MINI_FURRET, DS_MINI_MR_MIME, DS_MINI_PICHU, DS_MINI_DONPHAN,
       DS_MINI_CLEFFA, DS_MINI_TOGEPI, DS_MINI_DELIBIRD, DS_MINI_CHANSEY, DS_MINI_EEVEE };
enum { DS_MINI_HELP, DS_MINI_COUNTDOWN, DS_MINI_PLAY, DS_MINI_RESULT };
enum { DS_MINI_LAPS = 9, DS_MINI_ACTIONS = 2 };
typedef struct DsMiniGame { // MiniGames.java reads it as 21 numbers
    int game, phase, paused, seconds; // seconds: left, -1 without a clock
    int tournament, goal, level;      // goal: coins that win the tournament; level: of the computer, 0 to 3
    int human[4], wins[4];
    int score[4];                     // hearts, points, percent, laps or eggs, by game
    int record, fresh;                // mini_records.h, 0: none yet; fresh: set in this round
} DsMiniGame;
typedef struct DsMiniTexts {          // in the game's text language, with its <tags>
    char title[256], help[2048], actions[DS_MINI_ACTIONS][256];
} DsMiniTexts;

// Settings (gDS.*): read when the app starts, when the game starts and after each change in the launcher
void DiaulosDsReadSettings(void);
void DiaulosDsStart(void);  // the game starts: reads them, and whether this run has one screen (gDS.Split)
int DiaulosDsVisible(void); // the lower screen is there and switched on
int DiaulosDsOled(void);
// The idle page's lines. language: "en", "de" and so on, for the lower screen's own words
void DiaulosDsInfo(int started, const char* rom, const char* language, const char* languageRom); // (codes, "" for no ROM)

// ---- the game's thread ----
// The summary cards were published (battle_cards.c). rows: the party row of each card
void DiaulosDsPublish(const PortEnhBattleView* view, const int8_t rows[2][6], const int32_t shownRow[2]);
// The command menu of `side` runs a frame (BattleSelection_UpdateAllSides): enters what was touched
void DiaulosDsCommandFrame(uint8_t side);
// Switch after a KO (ko.c). The engine asks both sides for an action (BattleThread_RequestTurnChoices)
void DiaulosDsRequestChoices(uint8_t kind0, uint8_t kind1, uint8_t midTurn);
void DiaulosDsKoFrame(void);            // a frame of the command phase
int DiaulosDsKoInput(uint8_t side);     // the side's menu runs; true if the question has used the input
int DiaulosDsKoAsking(void);            // the match timers stand still
void DiaulosDsKoSwitch(uint8_t side);   // the opponent's next Pokémon is in: the player's switch, if one was chosen
// The buttons a touch stands for on the battle order screen, for controller `pad`
uint16_t DiaulosDsButtons(int pad);

// The controller on the lower screen or beside the game (TouchPad.java)
int DiaulosDsTouch(void);               // it is there, so the overlay of touch_controls.cpp is not needed
uint16_t DiaulosDsPad(int* x, int* y);  // the CONT_* bits it holds and its stick

// The team entry screen (fragment14): a list was set up; a frame of it, before its input
void DiaulosDsTeamReset(void);
void DiaulosDsTeamFrame(struct Fragment14State* screen);
void DiaulosDsRate(DsRated* out, const void* mon); // mon: the game's 0x58 byte record

// A picture begins (Gfx_SwapDisplayListBuffer): keeps the Pokédex up to date
void DiaulosDsFrame(void);

// A game picture was drawn or skipped (Port::PumpRspTasks), for the diagnostics
void DiaulosDsGameFrame(double taskMs, int skipped, uint64_t tick, double lagMs);
// The sound output stumbled (audio_out.cpp)
enum { DS_AUDIO_INIT, DS_AUDIO_OPEN, DS_AUDIO_EMPTY, DS_AUDIO_BACKLOG, DS_AUDIO_GAP, DS_AUDIO_QUEUE, DS_AUDIO_SUBMIT,
       DS_AUDIO_RESUME, DS_AUDIO_FIFO, DS_AUDIO_FAULTS };
void DiaulosDsAudioFault(int fault, uint64_t tick, int rate, double gapMs, double queuedMs, double targetMs, double ratio);
// The window's thread, once a frame: stores what was changed on the lower screen's Tools tab
void DiaulosDsPump(void);

// ---- between the game's side and panel.cpp ----
void DiaulosDsMiniFrame(void);              // each picture (catalog.c)
void DiaulosDsMiniJudge(DsMiniGame* state); // keeps a new record and fills in the last two fields
int DiaulosDsMiniStarts(int game);          // its texts are not there yet
void DiaulosDsSetMiniTexts(const DsMiniTexts* texts);
void DiaulosDsSetMini(const DsMiniGame* state);
void DiaulosDsSaveMiniRecords(void);        // the window's thread (DiaulosDsPump)
void DiaulosDsSetCatalog(const DsCatalog* catalog);
void DiaulosDsSetView(const DsView* view);
void DiaulosDsLanguage(const char* language);
int DiaulosDsKoSwitchOn(void);         // gDS.KoSwitch
int DiaulosDsKoNextOn(void);           // gDS.KoNext
void DiaulosDsKoNotice(const char* next); // each frame of the question, for the upper screen (ko_notice.cpp)
int DiaulosDsTeamOn(void);             // gDS.Pick
int DiaulosDsBattleAdviceOn(void);     // gDS.BattleAdvice
int DiaulosDsAdviceOn(void);           // gDS.Advice, with gDS.Pick
int DiaulosDsCreateOn(void);           // gDS.Create, with both
void DiaulosDsSetTeamPool(const DsTeamPool* pool);
void DiaulosDsSetTeam(const DsTeamState* state);
void DiaulosDsTeamEnd(void);
int DiaulosDsTakeWorkshop(int values[6][24]);
void DiaulosDsWorkshopResult(int result);
int DiaulosDsTakeTeam(int values[6]);  // DS_TEAM_ADD.. once, 0 without one
uint16_t DiaulosDsTeamButtons(void);
int DiaulosDsTakeTouch(void); // DS_MOVE.. or DS_SWITCH.. once, 0 without one
int DiaulosDsTakeCry(void);   // the species whose cry the Pokédex asked for, once, 0 without one

#else

static inline int DiaulosDsVisible(void) { return 0; }
static inline void DiaulosDsPublish(const PortEnhBattleView* view, const int8_t rows[2][6], const int32_t shownRow[2]) {
    (void)view, (void)rows, (void)shownRow;
}
static inline void DiaulosDsCommandFrame(uint8_t side) { (void)side; }
static inline void DiaulosDsFrame(void) {}
static inline void DiaulosDsRequestChoices(uint8_t kind0, uint8_t kind1, uint8_t midTurn) {
    (void)kind0, (void)kind1, (void)midTurn;
}
static inline void DiaulosDsKoFrame(void) {}
static inline int DiaulosDsKoInput(uint8_t side) { (void)side; return 0; }
static inline int DiaulosDsKoAsking(void) { return 0; }
static inline void DiaulosDsKoSwitch(uint8_t side) { (void)side; }
static inline void DiaulosDsPump(void) {}
struct Fragment14State;
static inline void DiaulosDsTeamReset(void) {}
static inline void DiaulosDsTeamFrame(struct Fragment14State* screen) { (void)screen; }
static inline uint16_t DiaulosDsButtons(int pad) { (void)pad; return 0; }

#endif

#ifdef __cplusplus
}
#endif

#endif // DIAULOS_DS_PANEL_H
