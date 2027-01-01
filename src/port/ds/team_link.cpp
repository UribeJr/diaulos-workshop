// The team entry screen's Pokémon and party on their way to the lower screen (team_entry.c), and its taps on the way
// back (TeamPick.java).
#include "panel.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <mutex>
#include <string>

#include <jni.h>
#include <nlohmann/json.hpp>

#include "rated.h"
#include "workshop.h"

namespace {
using Clock = std::chrono::steady_clock;
using Json = nlohmann::json;
using Ds::Rated;

std::mutex lock;
std::string pool;
int generation = 0;
DsTeamState state{};
Clock::time_point published{};
bool shown = false;
struct {
    int action = 0;
    std::array<int, 6> values{};
    Clock::time_point until{};
} tap;
uint16_t buttons = 0;
std::array<int, WS_SLOTS*WS_FIELDS> workshop{};
bool workshopPending = false;
int workshopResult = 0;
Clock::time_point buttonsUntil{};

// The screen publishes every frame. A reset of the game ends it without a word.
bool Current() { return shown && Clock::now() - published < std::chrono::milliseconds(500); }
} // namespace

void DiaulosDsSetTeamPool(const DsTeamPool* p) {
    Json mons = Json::array(), foes = Json::array(), moves = Json::array(), items = Json::array();
    for (int i = 0; i < p->count; ++i) mons.push_back(Json::array({ p->mons[i].name, p->mons[i].source, Rated(p->mons[i].rated) }));
    for (int i = 0; i < p->trainers; ++i) {
        Json team = Json::array();
        for (const auto& mon : p->foes[i]) {
            if (mon.species != 0) team.push_back(Rated(mon));
        }
        foes.push_back(std::move(team));
    }
    for (const auto& name : p->moves) moves.push_back(name);
    for (const auto& name : p->items) items.push_back(name);
    std::string bytes = Json::array({ std::move(mons), std::move(foes), std::move(moves), p->rentals, p->title, p->room,
                                      p->round2, p->minLevel, p->maxLevel, p->levelCap, p->unique, p->registering, p->castle,
                                      p->advice, p->create, std::move(items) })
                            .dump(-1, ' ', false, Json::error_handler_t::replace);
    std::lock_guard<std::mutex> guard(lock);
    pool.swap(bytes);
    ++generation;
    tap = {};
}

void DiaulosDsSetTeam(const DsTeamState* next) {
    std::lock_guard<std::mutex> guard(lock);
    state = *next;
    published = Clock::now();
    shown = true;
}

void DiaulosDsTeamEnd(void) {
    std::lock_guard<std::mutex> guard(lock);
    shown = false;
    workshopPending = false;
    tap = {};
    buttons = 0;
}

int DiaulosDsTakeTeam(int values[6]) {
    std::lock_guard<std::mutex> guard(lock);
    if (tap.action == 0) return 0;
    const int action = Clock::now() < tap.until ? tap.action : 0;
    std::copy(tap.values.begin(), tap.values.end(), values);
    tap = {};
    return action;
}

uint16_t DiaulosDsTeamButtons(void) {
    std::lock_guard<std::mutex> guard(lock);
    return buttons != 0 && Clock::now() < buttonsUntil && Current() ? buttons : 0;
}

#define TEAM_JNI(name) Java_io_github_exusxt_diaulosds_TeamPick_##name

// {pool, screen, may enter, six entries}, or null outside the team entry screen
extern "C" JNIEXPORT jintArray JNICALL TEAM_JNI(state)(JNIEnv* env, jclass) {
    jint values[9];
    {
        std::lock_guard<std::mutex> guard(lock);
        if (!Current() || !DiaulosDsVisible()) return nullptr;
        values[0] = generation;
        values[1] = state.screen;
        values[2] = state.canEnter;
        std::copy(state.team, state.team + 6, values + 3);
    }
    jintArray result = env->NewIntArray(9);
    if (result != nullptr) env->SetIntArrayRegion(result, 0, 9, values);
    return result;
}

extern "C" JNIEXPORT jbyteArray JNICALL TEAM_JNI(pool)(JNIEnv* env, jclass) {
    std::lock_guard<std::mutex> guard(lock);
    const jsize size = static_cast<jsize>(pool.size());
    jbyteArray result = env->NewByteArray(size);
    if (result != nullptr) env->SetByteArrayRegion(result, 0, size, reinterpret_cast<const jbyte*>(pool.data()));
    return result;
}

extern "C" JNIEXPORT void JNICALL TEAM_JNI(send)(JNIEnv* env, jclass, jint from, jint action, jintArray given) {
    std::array<int, 6> values;
    values.fill(-1);
    if (given != nullptr) {
        env->GetIntArrayRegion(given, 0, std::min<jsize>(6, env->GetArrayLength(given)), values.data());
    }
    std::lock_guard<std::mutex> guard(lock);
    if (!Current() || from != generation) return;
    if (action == DS_TEAM_BUTTON) {
        // The game's own questions are answered with its buttons: B, A, up, down
        static constexpr uint16_t kButtons[4] = { 0x4000, 0x8000, 0x0800, 0x0400 };
        if (state.screen <= DS_TEAM_READY || values[0] < 0 || values[0] > 3) return;
        buttons = kButtons[values[0]];
        buttonsUntil = Clock::now() + std::chrono::milliseconds(110);
    } else if (state.screen <= DS_TEAM_READY && action >= DS_TEAM_ADD && action <= DS_TEAM_TAKE) {
        // Taken as soon as the list accepts buttons again
        tap.action = action;
        tap.values = values;
        tap.until = Clock::now() + std::chrono::milliseconds(500);
    }
}

int DiaulosDsTakeWorkshop(int values[WS_SLOTS][WS_FIELDS]) {
    std::lock_guard<std::mutex> guard(lock);
    if (!workshopPending) return 0;
    std::memcpy(values, workshop.data(), sizeof(int)*WS_SLOTS*WS_FIELDS);
    workshopPending = false;
    return 1;
}
void DiaulosDsWorkshopResult(int result) {
    std::lock_guard<std::mutex> guard(lock);
    workshopResult = result;
}
extern "C" JNIEXPORT jboolean JNICALL TEAM_JNI(loadWorkshop)(JNIEnv* env, jclass, jint from, jintArray values) {
    if (!values || env->GetArrayLength(values) != WS_SLOTS*WS_FIELDS) return JNI_FALSE;
    std::array<int, WS_SLOTS*WS_FIELDS> next{};
    env->GetIntArrayRegion(values, 0, next.size(), next.data());
    std::lock_guard<std::mutex> guard(lock);
    if (!Current() || from != generation || state.screen != DS_TEAM_READY) return JNI_FALSE;
    for (int index : state.team) if (index != -1) return JNI_FALSE;
    workshop = next;
    workshopPending = true;
    workshopResult = 0;
    return JNI_TRUE;
}
extern "C" JNIEXPORT jint JNICALL TEAM_JNI(workshopResult)(JNIEnv*, jclass) {
    std::lock_guard<std::mutex> guard(lock);
    int result = workshopResult;
    workshopResult = 0;
    return result;
}
