// Diaulos DS: the running mini-game on its way from mini_games.c (the game's thread) to the lower screen
// (MiniGames.java, Android's UI thread), and the personal records.
#include "mini_records.h"

#include <atomic>
#include <chrono>
#include <mutex>
#include <string>

#include <jni.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include <nlohmann/json.hpp>

namespace {
using Clock = std::chrono::steady_clock;
using Json = nlohmann::json;

std::mutex lock; // the next five
DsMiniTexts texts;
int textsOf = 0;
DsMiniGame state{};
Clock::time_point published{};
bool shown = false;

MiniRecords records;                           // the game's thread
std::atomic<int> unsaved[DS_MINI_EEVEE + 1]{};

std::string RecordKey(int game) { return "gDS.Record.Mini" + std::to_string(game); }

// A game publishes with every picture, also while it is paused. Its end says nothing
bool Current() { return shown && Clock::now() - published < std::chrono::seconds(1); }
} // namespace

void DiaulosDsMiniJudge(DsMiniGame* now) {
    const int value = records.judge(*now), waiting = unsaved[now->game];
    now->record = waiting != 0 ? waiting : CVarGetInteger(RecordKey(now->game).c_str(), 0);
    if (value > 0 && MiniRecords::better(now->game, value, now->record)) {
        unsaved[now->game] = now->record = value;
        records.beaten();
    }
    now->fresh = records.isFresh();
}

// Only the window's thread changes settings
void DiaulosDsSaveMiniRecords(void) {
    bool changed = false;
    for (int game = 1; game <= DS_MINI_EEVEE; ++game) {
        int value = unsaved[game];
        if (value == 0) continue;
        CVarSetInteger(RecordKey(game).c_str(), value);
        unsaved[game].compare_exchange_strong(value, 0); // (the setting is there before the waiting value goes)
        changed = true;
    }
    if (changed) CVarSave();
}

// Read again after a break, so they follow a change of the text language
int DiaulosDsMiniStarts(int game) {
    std::lock_guard<std::mutex> guard(lock);
    const bool starts = textsOf != game || !Current();
    textsOf = game;
    return starts;
}

void DiaulosDsSetMiniTexts(const DsMiniTexts* next) {
    std::lock_guard<std::mutex> guard(lock);
    texts = *next;
}

void DiaulosDsSetMini(const DsMiniGame* next) {
    std::lock_guard<std::mutex> guard(lock);
    state = *next;
    published = Clock::now();
    shown = true;
}

#define DS_JNI(name) Java_io_github_exusxt_diaulosds_MiniGames_##name

// The fields of DsMiniGame in their order, or null outside the games
extern "C" JNIEXPORT jintArray JNICALL DS_JNI(state)(JNIEnv* env, jclass) {
    constexpr int kFields = 21;
    static_assert(sizeof(DsMiniGame) == kFields * sizeof(jint));
    DsMiniGame now;
    {
        std::lock_guard<std::mutex> guard(lock);
        if (!Current() || !DiaulosDsVisible()) return nullptr;
        now = state;
    }
    jintArray result = env->NewIntArray(kFields);
    if (result != nullptr) env->SetIntArrayRegion(result, 0, kFields, reinterpret_cast<const jint*>(&now));
    return result;
}

// [title, instructions, [what the keys do]]
extern "C" JNIEXPORT jbyteArray JNICALL DS_JNI(texts)(JNIEnv* env, jclass) {
    Json all;
    {
        std::lock_guard<std::mutex> guard(lock);
        all = Json::array({ texts.title, texts.help, Json::array({ texts.actions[0], texts.actions[1] }) });
    }
    const std::string bytes = all.dump(-1, ' ', false, Json::error_handler_t::replace);
    jbyteArray result = env->NewByteArray(static_cast<jsize>(bytes.size()));
    if (result != nullptr) {
        env->SetByteArrayRegion(result, 0, static_cast<jsize>(bytes.size()), reinterpret_cast<const jbyte*>(bytes.data()));
    }
    return result;
}
