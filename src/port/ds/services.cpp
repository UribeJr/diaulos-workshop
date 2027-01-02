#include "services.h"

#include <atomic>
#include <deque>
#include <mutex>
#include <utility>

#include <SDL3/SDL.h>
#include <jni.h>

namespace {
std::mutex lock; // the strings and lists below: written on Android's threads, read on the launcher's
std::string release;
std::deque<Ds::RecompaFile> files;
std::atomic<bool> releaseReady{ false }, recompaInstalled{ false }, recompaListed{ false };
bool checking = false, silent = false; // (the launcher's thread only)

// Calls a method of the activity without a result
template <typename... Args> bool CallActivity(const char* name, const char* signature, Args... args) {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (env == nullptr || activity == nullptr) return false;
    jclass type = env->GetObjectClass(activity);
    jmethodID method = env->GetMethodID(type, name, signature);
    if (method != nullptr) env->CallVoidMethod(activity, method, args...);
    const bool failed = env->ExceptionCheck();
    if (failed) env->ExceptionClear();
    env->DeleteLocalRef(type);
    env->DeleteLocalRef(activity);
    return method != nullptr && !failed;
}

std::string Copy(JNIEnv* env, jstring value) {
    const char* chars = value != nullptr ? env->GetStringUTFChars(value, nullptr) : nullptr;
    std::string text = chars != nullptr ? chars : "";
    if (chars != nullptr) env->ReleaseStringUTFChars(value, chars);
    return text;
}

void Finish(std::string result) {
    std::lock_guard<std::mutex> guard(lock);
    release = std::move(result);
    releaseReady = true;
}
} // namespace

void Ds::OpenWorkshop(const std::string& rom) {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    jstring path = env != nullptr ? env->NewStringUTF(rom.c_str()) : nullptr;
    if (path == nullptr) return;
    CallActivity("openWorkshopLibrary", "(Ljava/lang/String;)V", path);
    env->DeleteLocalRef(path);
}

void Ds::CheckRelease(bool automatic) {
    if (checking) {
        if (!automatic) silent = false; // (the player asked while the automatic check runs)
        return;
    }
    checking = true;
    silent = automatic;
    if (!CallActivity("checkRelease", "(Z)V", static_cast<jboolean>(automatic))) Finish("-");
}

bool Ds::CheckingRelease() { return checking; }

bool Ds::TakeRelease(std::string& result) {
    if (!releaseReady) return false;
    {
        std::lock_guard<std::mutex> guard(lock);
        result = std::exchange(release, {});
        releaseReady = false;
    }
    checking = false;
    if (result.empty()) { // the automatic check already ran today
        if (!silent) CheckRelease(false);
        return false;
    }
    return !silent || result[0] == 'v';
}

bool Ds::RecompaInstalled() { return recompaInstalled; }
bool Ds::RecompaListed() { return recompaInstalled && recompaListed; }
void Ds::OpenRecompa() { CallActivity("openRecompa", "()V"); }

void Ds::RequestRecompa(const std::string& asset) {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    jstring id = env != nullptr ? env->NewStringUTF(asset.c_str()) : nullptr;
    if (id == nullptr) return;
    CallActivity("requestRecompa", "(Ljava/lang/String;)V", id);
    env->DeleteLocalRef(id);
}

bool Ds::TakeRecompaFile(RecompaFile& file) {
    std::lock_guard<std::mutex> guard(lock);
    if (files.empty()) return false;
    file = std::move(files.front());
    files.pop_front();
    return true;
}

extern "C" JNIEXPORT void JNICALL Java_io_github_exusxt_diaulosds_ReleaseCheck_completed(JNIEnv* env, jclass, jstring result) {
    Finish(Copy(env, result));
}

#define DS_JNI(name) Java_io_github_exusxt_diaulosds_DiaulosDsActivity_##name

extern "C" JNIEXPORT void JNICALL DS_JNI(recompaState)(JNIEnv*, jclass, jboolean installed, jboolean listed) {
    recompaInstalled = installed;
    recompaListed = listed;
}

extern "C" JNIEXPORT void JNICALL DS_JNI(recompaFile)(JNIEnv* env, jclass, jstring asset, jstring uri, jstring error,
                                                      jboolean asked) {
    Ds::RecompaFile file{ Copy(env, asset), Copy(env, uri), Copy(env, error), asked != JNI_FALSE };
    std::lock_guard<std::mutex> guard(lock);
    files.push_back(std::move(file));
}
