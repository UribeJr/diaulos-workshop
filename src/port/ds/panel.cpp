// Diaulos DS: the lower screen's native half. The game's thread hands over a copy of what the battle shows
// (battle.c); BattlePanel.java reads it on Android's UI thread and sends touches back. Both sides only meet here,
// under one lock.
#include "panel.h"

#include "Engine.h"
#include "frame_timing.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>
#include <string>

#include <jni.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include <nlohmann/json.hpp>

#include "rated.h"
#include "ds/prime_cup.h"

extern "C" int32_t RomTable_GetArchiveAddress(int32_t archive);

namespace {
using Clock = std::chrono::steady_clock;
using Json = nlohmann::json;

std::atomic<bool> attached{ false }; // the presentation is on the second display
std::atomic<int> panelOn{ -1 };      // gDS.Panel, -1 before the settings were read
std::atomic<bool> oled{ false };
std::atomic<int> split{ 0 };         // one screen: 1 with a 4:3 picture, 2 with a 16:9 one
std::atomic<int> options{ 0 };
std::atomic<bool> koSwitch{ false }, koNext{ false }, primeCup{ false };
std::atomic<int> cry{ 0 };             // the species to hear
std::atomic<int64_t> cryUntil{ 0 };

std::mutex lock; // everything below
DsView view;
bool viewSet = false;
Clock::time_point viewTime;
struct {
    int code = 0;
    Clock::time_point until;
} touch;
bool started = false;
std::string romLabel, languageCode, languageRomCode;
DsCatalog catalog;
int catalogVersion = 0; // 0: none yet

// A battle publishes every frame: an older view is a battle or an order screen that has ended
bool ViewFresh() {
    return viewSet && Clock::now() - viewTime < std::chrono::milliseconds(250);
}

bool IsPick(int code) { return code >= DS_PICK && code <= DS_REFUSE; }

jbyteArray Bytes(JNIEnv* env, const std::string& text) {
    jbyteArray result = env->NewByteArray(static_cast<jsize>(text.size()));
    if (result != nullptr) {
        env->SetByteArrayRegion(result, 0, static_cast<jsize>(text.size()), reinterpret_cast<const jbyte*>(text.data()));
    }
    return result;
}

std::string Text(const Json& json) { return json.dump(-1, ' ', false, Json::error_handler_t::replace); }

uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

// The file `index` (from 1) of a ROM archive if it has `size` bytes: a 16-byte header with the number of files at 12,
// then 16 bytes for each with its offset and size (Icon_LoadImage reads the icons the same way)
const uint8_t* ArchiveFile(int archive, uint32_t index, uint32_t size) {
    const uint8_t* rom = Port::RomData();
    const size_t end = Port::RomSize();
    const size_t base = static_cast<uint32_t>(RomTable_GetArchiveAddress(archive));
    if (rom == nullptr || base == 0 || base + 16 > end) return nullptr; // (the table is read when the game boots)
    if (index < 1 || index > Be32(rom + base + 12) || base + 16 * (size_t(index) + 1) > end) return nullptr;
    const uint8_t* entry = rom + base + 16 * size_t(index);
    const size_t start = base + Be32(entry);
    return Be32(entry + 4) == size && start + size <= end ? rom + start : nullptr;
}

// Whether the view waits for this touch now
bool Accepts(const DsView& v, int code) {
    const hu_side& mine = v.battle.sides[v.me];
    if (!v.battle.orderSelect) {
        if (code == DS_STAY) return v.ko != DS_KO_NONE;
        if (code == DS_CHANGE) return v.ko == DS_KO_ASK;
        if (code == DS_PASS) return v.ko == DS_KO_NONE && v.lock >= DS_LOCK_BIDE;
        if (code >= DS_MOVE && code < DS_MOVE + 4) return v.ko == DS_KO_NONE && v.canUse[code - DS_MOVE] != 0;
        for (int i = 0; i < mine.count; ++i) {
            if (v.canSwitch[i] && code == DS_SWITCH + v.row[i]) return true;
        }
        return false;
    }
    switch (v.pickState) {
        case DS_PICK_ORDER:
            return code == DS_TAKE_BACK || (code >= DS_PICK && code < DS_PICK + mine.count && !v.order[code - DS_PICK]);
        case DS_PICK_CONFIRM: return code == DS_ACCEPT || code == DS_REFUSE;
        case DS_PICK_LEVELS: return code == DS_REFUSE;
        default: return false;
    }
}

// The controller. A tap can be over before the game looks: every button stays down for at least this long
constexpr auto kTap = std::chrono::milliseconds(70);
std::mutex padLock;
unsigned padHeld = 0;
Clock::time_point padUntil[16]{};
int padX = 0, padY = 0;
} // namespace

void DiaulosDsReadSettings(void) {
    oled = CVarGetInteger("gDS.Oled", 0) != 0;
    options = (CVarGetInteger("gDS.Foe", 1) ? DS_FOE : 0) | (CVarGetInteger("gDS.Animate", 1) ? DS_ANIMATE : 0) |
              (CVarGetInteger("gDS.Details", 1) ? DS_DETAILS : 0) | (CVarGetInteger("gDS.Matchup", 0) ? DS_MATCHUP : 0) |
              (CVarGetInteger("gDS.Stages", 1) ? DS_STAGES : 0) | (CVarGetInteger("gDS.Dex", 1) ? DS_DEX : 0) |
              (CVarGetInteger("gDS.Tools", 0) ? DS_TOOLS : 0) | (CVarGetInteger("gDS.Team", 0) ? DS_TEAM : 0) |
              (CVarGetInteger("gDS.Pick", 1) ? DS_BUILD : 0) | (CVarGetInteger("gDS.BattleAdvice", 0) ? DS_BATTLE : 0) |
              (CVarGetInteger("gDS.Touch", 0) ? DS_TOUCH : 0);
    if ((options & DS_BUILD) && CVarGetInteger("gDS.Advice", 0)) {
        options = options | DS_ADVICE | (CVarGetInteger("gDS.Create", 0) ? DS_CREATE : 0);
    }
    koSwitch = CVarGetInteger("gDS.KoSwitch", 0) != 0;
    primeCup = CVarGetInteger("gDS.PrimeCup", 0) != 0;
    koNext = CVarGetInteger("gDS.KoNext", 0) != 0;
    panelOn = split != 0 || CVarGetInteger("gDS.Panel", 1) != 0;
}

void DiaulosDsStart(void) {
    if (CVarGetInteger("gDS.Split", 1)) split = Port::AspectSetting() == 1 ? 2 : 1;
    DiaulosDsReadSettings();
}

int DiaulosDsVisible(void) { return attached && panelOn == 1; }
int DiaulosDsOled(void) { return oled; }
int DiaulosDsTeamOn(void) { return (options & DS_BUILD) != 0; }
int DiaulosDsBattleAdviceOn(void) { return (options & DS_BATTLE) != 0; }
int DiaulosDsAdviceOn(void) { return (options & DS_ADVICE) != 0; }
int DiaulosDsCreateOn(void) { return (options & DS_CREATE) != 0; }
int DiaulosDsPrimeCupOn(void) { return primeCup; }
int DiaulosDsKoSwitchOn(void) { return koSwitch; }
int DiaulosDsKoNextOn(void) { return koSwitch && koNext; }

void DiaulosDsInfo(int running, const char* rom, const char* language, const char* languageRom) {
    std::lock_guard<std::mutex> guard(lock);
    started = running != 0;
    if (romLabel != rom) romLabel = rom;
    if (languageCode != language) languageCode = language;
    if (languageRomCode != languageRom) languageRomCode = languageRom;
}

void DiaulosDsLanguage(const char* language) {
    std::lock_guard<std::mutex> guard(lock);
    if (languageCode != language) languageCode = language;
}

void DiaulosDsSetView(const DsView* next) {
    std::lock_guard<std::mutex> guard(lock);
    view = *next;
    viewSet = true;
    viewTime = Clock::now();
}

void DiaulosDsSetCatalog(const DsCatalog* next) {
    std::lock_guard<std::mutex> guard(lock);
    if (catalogVersion != 0 && std::memcmp(&catalog, next, sizeof catalog) == 0) return;
    catalog = *next;
    ++catalogVersion;
}

int DiaulosDsTakeTouch(void) {
    std::lock_guard<std::mutex> guard(lock);
    if (touch.code == 0 || IsPick(touch.code)) return 0;
    const int code = Clock::now() < touch.until ? touch.code : 0;
    touch.code = 0;
    return code;
}

// (Outside the game's own scenes, as in the GB Tower, nothing asks: a request must not sound minutes later)
int DiaulosDsTakeCry(void) {
    const int species = cry.exchange(0);
    return Clock::now().time_since_epoch().count() < cryUntil ? species : 0;
}

int DiaulosDsTouch(void) { return DiaulosDsVisible() && (split != 0 || (options & DS_TOUCH)); }

uint16_t DiaulosDsPad(int* x, int* y) {
    *x = *y = 0;
    if (!DiaulosDsTouch()) return 0;
    const auto now = Clock::now();
    std::lock_guard<std::mutex> guard(padLock);
    unsigned pressed = padHeld;
    for (int i = 0; i < 16; ++i) {
        if (now < padUntil[i]) pressed |= 1u << i;
    }
    *x = padX;
    *y = padY;
    return static_cast<uint16_t>(pressed);
}

// Held for a moment, as a button is: the game reads the pads once a frame and looks for new presses
uint16_t DiaulosDsButtons(int pad) {
    if (!DiaulosDsVisible()) return 0;
    if (pad == 0) {
        if (const uint16_t held = DiaulosDsTeamButtons()) return held;
    }
    std::lock_guard<std::mutex> guard(lock);
    if (!IsPick(touch.code) || pad != view.pad || Clock::now() >= touch.until) return 0;
    // B, C-Left, C-Up, A, C-Down, C-Right pick the entries 1 to 6 (func_81404DE4)
    static constexpr uint16_t kPicks[6] = { 0x4000, 0x0002, 0x0008, 0x8000, 0x0004, 0x0001 };
    switch (touch.code) {
        case DS_TAKE_BACK: return 0x0020;        // L
        case DS_ACCEPT: return 0x0800 | 0x8000;  // D-Up selects the upper answer, A gives it
        case DS_REFUSE: return 0x4000;           // B
        default: return kPicks[touch.code - DS_PICK];
    }
}

#define DS_JNI(name) Java_io_github_exusxt_diaulosds_BattlePanel_##name

extern "C" JNIEXPORT jint JNICALL DS_JNI(setting)(JNIEnv*, jclass) { return panelOn; }
extern "C" JNIEXPORT jboolean JNICALL DS_JNI(oledEnabled)(JNIEnv*, jclass) { return oled; }

extern "C" JNIEXPORT void JNICALL DS_JNI(visible)(JNIEnv*, jclass, jboolean on) {
    std::lock_guard<std::mutex> guard(lock);
    touch.code = 0;
    attached = on;
}

extern "C" JNIEXPORT void JNICALL DS_JNI(press)(JNIEnv*, jclass, jint code) {
    if (!DiaulosDsVisible()) return;
    std::lock_guard<std::mutex> guard(lock);
    if (!ViewFresh() || !Accepts(view, code)) return;
    touch.code = code;
    touch.until = Clock::now() + std::chrono::milliseconds(IsPick(code) ? 110 : 350);
}

extern "C" JNIEXPORT void JNICALL DS_JNI(cry)(JNIEnv*, jclass, jint species) {
    if (species < 1 || species > DS_SPECIES) return;
    cryUntil = (Clock::now() + std::chrono::milliseconds(500)).time_since_epoch().count();
    cry = species;
}

extern "C" JNIEXPORT void JNICALL DS_JNI(timing)(JNIEnv*, jclass, jlong ns, jboolean frame) { DsTiming::panel(ns, frame); }

// [game running, ROM, language code, the language ROM's code]
extern "C" JNIEXPORT jbyteArray JNICALL DS_JNI(info)(JNIEnv* env, jclass) {
    std::lock_guard<std::mutex> guard(lock);
    return Bytes(env, Text(Json::array({ started, romLabel, languageCode, languageRomCode })));
}

// A Pokémon's icon as ARGB pixels, the first one its width; null before the game has booted. Read from the ROM, where
// the icons are plain 40 x 40 RGBA5551 pictures, so the game's own memory is not touched from this thread.
extern "C" JNIEXPORT jintArray JNICALL DS_JNI(icon)(JNIEnv* env, jclass, jint species) {
    constexpr int kSize = 40, kSmeargle = 235;
    if (species < 1 || species > DS_SPECIES) return nullptr;
    const uint8_t* icon = species == kSmeargle ? ArchiveFile(0x12, 1, kSize * kSize * 2)
                                               : ArchiveFile(4, static_cast<uint32_t>(species), kSize * kSize * 2);
    if (icon == nullptr) return nullptr;
    jint pixels[1 + kSize * kSize];
    pixels[0] = kSize;
    for (int i = 0; i < kSize * kSize; ++i, icon += 2) {
        const uint32_t v = uint32_t(icon[0]) << 8 | icon[1];
        const auto channel = [v](int shift) { return ((v >> shift) & 31) * 255 / 31; };
        pixels[1 + i] = static_cast<jint>((v & 1 ? 0xFF000000u : 0u) | channel(11) << 16 | channel(6) << 8 | channel(1));
    }
    jintArray result = env->NewIntArray(1 + kSize * kSize);
    if (result != nullptr) env->SetIntArrayRegion(result, 0, 1 + kSize * kSize, pixels);
    return result;
}

// The Pokédex unless the caller has this version: [version, entries [name, type 1, type 2, stats], type chart, options]
extern "C" JNIEXPORT jbyteArray JNICALL DS_JNI(catalog)(JNIEnv* env, jclass, jint version) {
    static DsCatalog c; // (one UI thread)
    int now;
    {
        std::lock_guard<std::mutex> guard(lock);
        if (catalogVersion == version || !(options & (DS_DEX | DS_TOOLS | DS_TEAM | DS_BUILD | DS_BATTLE | DS_TOUCH))) return nullptr;
        now = catalogVersion;
        c = catalog;
    }
    Json entries = Json::array(), chart = Json::array();
    for (int i = 0; i <= DS_SPECIES; ++i) entries.push_back(Json::array({ c.names[i], c.types[i][0], c.types[i][1], c.stats[i] }));
    for (int i = 0; i < c.typeCount; ++i) {
        Json row = Json::array();
        for (int k = 0; k < c.typeCount; ++k) row.push_back(c.chart[i][k]);
        chart.push_back(std::move(row));
    }
    return Bytes(env, Text(Json::array({ now, std::move(entries), std::move(chart), int(options) })));
}

// What BattlePanel.java draws; the array's fields are named in its class Field
extern "C" JNIEXPORT jbyteArray JNICALL DS_JNI(snapshot)(JNIEnv* env, jclass) {
    static DsView v; // (one UI thread)
    {
        std::lock_guard<std::mutex> guard(lock);
        if (!DiaulosDsVisible() || !ViewFresh()) return nullptr;
        v = view;
    }
    const PortEnhBattleView& b = v.battle;
    const int me = v.me, foe = !v.me;
    const hu_side& mine = b.sides[me];

    // In battle: the Pokémon brought, in the order they were picked (the party rows' order)
    int cards[HU_SIDE_MAX], count = 0;
    for (int i = 0; i < mine.count; ++i) {
        if (b.orderSelect || (mine.cards[i].flags & HU_CARD_F_PICKED)) cards[count++] = i;
    }
    if (!b.orderSelect) {
        std::sort(cards, cards + count, [&](int x, int y) { return v.row[x] < v.row[y]; });
    }
    Json team = Json::array(), moves = Json::array(), opponent = Json::array();
    for (int n = 0; n < count; ++n) {
        const int i = cards[n];
        const hu_card& c = mine.cards[i];
        const bool active = !b.orderSelect && (c.flags & HU_CARD_F_ACTIVE);
        const int action = b.orderSelect ? (Accepts(v, DS_PICK + i) ? DS_PICK + i : 0)
                                         : (v.canSwitch[i] ? DS_SWITCH + v.row[i] : 0);
        team.push_back(Json::array({ b.names[me][i], c.level, c.hp, c.max_hp, int(c.status), active, c.species, action,
                                     v.order[i], b.gender[me][i], b.items[me][i] }));
        if (!active) continue;
        for (int k = 0; k < 4; ++k) {
            const DsMove& m = v.moves[k];
            moves.push_back(Json::array({ b.moves[me][i][k], v.pp[k], m.type, v.canUse[k] ? DS_MOVE + k : 0, m.matchup,
                                          m.typeName, m.power, m.accuracy, m.description, v.blocked[k] != 0 }));
        }
    }
    if (!b.orderSelect && (options & DS_FOE)) {
        for (int i = 0; i < b.sides[foe].count; ++i) {
            const hu_card& c = b.sides[foe].cards[i];
            if (!(c.flags & HU_CARD_F_ACTIVE)) continue;
            opponent = Json::array({ b.names[foe][i], c.hp, c.max_hp, int(c.status), v.foeTypes[0], v.foeTypes[1],
                                     v.foeTypeIds[0], v.foeTypeIds[1], i, b.gender[foe][i], c.level, b.items[foe][i], c.species });
            break;
        }
    }
    // The team helper: [how many to pick, level limit, own damaging moves [name, type] by card, opponents [name, species],
    // both sides for the battle calculation]
    Json helper = Json::array();
    if (b.orderSelect && (options & DS_TEAM)) {
        Json own = Json::array(), foes = Json::array();
        for (int i = 0; i < mine.count; ++i) {
            Json attacks = Json::array();
            for (int k = 0; k < HU_CARD_MOVES; ++k) {
                if (v.damaging[i][k]) attacks.push_back(Json::array({ b.moves[me][i][k], b.moveTypes[me][i][k] }));
            }
            own.push_back(std::move(attacks));
        }
        for (int i = 0; i < b.sides[foe].count; ++i) foes.push_back(Json::array({ b.names[foe][i], b.sides[foe].cards[i].species }));
        Json rated[2] = { Json::array(), Json::array() };
        for (int n = 0; n < 2; ++n) {
            const int s = n == 0 ? me : foe;
            for (int i = 0; i < b.sides[s].count; ++i) rated[n].push_back(Ds::Rated(v.rated[s][i]));
        }
        helper = Json::array({ v.pickCount, v.levelLimit, std::move(own), std::move(foes), std::move(rated[0]), std::move(rated[1]) });
    }
    // Switch after a KO: [DS_KO_*, the next opponent's species and name, the own Pokémon against it in the team's order
    // [attack, defense, move, its type], whether the one that is out has raised its stats]
    Json ko = Json::array();
    if (!b.orderSelect && v.ko != DS_KO_NONE) {
        Json advice = Json::array();
        for (int n = 0; n < count && v.koSpecies != 0 && (options & DS_TEAM); ++n) {
            const auto& a = v.advice[cards[n]];
            advice.push_back(Json::array({ a.attack, a.defense, a.move, a.type }));
        }
        int raised = 0;
        for (const int8_t stage : v.stages[me]) raised += stage;
        ko = Json::array({ v.ko, v.koSpecies, v.koName, std::move(advice), raised > 0 });
    }
    return Bytes(env, Text(Json::array({ b.orderSelect ? int(v.pickState) : -1, team, moves, opponent, int(options),
                                         Json::array({ v.stages[me], v.stages[foe] }), std::move(helper), std::move(ko),
                                         int(v.lock), v.held != 0, Ds::Fight(v.fight) })));
}

#define PAD_JNI(name) Java_io_github_exusxt_diaulosds_TouchPad_##name

extern "C" JNIEXPORT jboolean JNICALL PAD_JNI(enabled)(JNIEnv*, jclass) { return (options & DS_TOUCH) != 0; }
extern "C" JNIEXPORT jint JNICALL PAD_JNI(split)(JNIEnv*, jclass) { return split; }

extern "C" JNIEXPORT void JNICALL PAD_JNI(send)(JNIEnv*, jclass, jint buttons, jint x, jint y) {
    const auto until = Clock::now() + kTap;
    std::lock_guard<std::mutex> guard(padLock);
    for (int i = 0; i < 16; ++i) {
        if ((buttons & ~padHeld) >> i & 1) padUntil[i] = until;
    }
    padHeld = static_cast<unsigned>(buttons) & 0xffff;
    padX = std::clamp<int>(x, -80, 80);
    padY = std::clamp<int>(y, -80, 80);
}
