// Diaulos DS: the Tools tab's native half (PanelTools.java) and the diagnostics.
#include "services.h"
#include "audio_diagnostics.h"
#include "panel.h"

#include "launcher_reliability.h"
#include "pacing.h"
#include "sound_settings.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <thread>

#include <SDL3/SDL.h>
#include <android/log.h>
#include <jni.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include <ship/core/Context.h>
#include <unistd.h>

extern "C" double Port_Speed();
namespace Port {
void ApplySoundSettings();
}

namespace fs = std::filesystem;

namespace {
// ---- settings changed on the lower screen: Android's thread notes them, the window's thread stores them ----

// Kept in line with PanelTools.java
constexpr const char* kKeys[] = { "gSound.Master", "gSound.Music", "gSound.Effects", "gSound.Voices", "gSound.GameBoy",
                                  "gSound.On", "gSound.MuteInBackground", "gSound.Delay", "gDS.Oled" };
constexpr int kCount = sizeof kKeys / sizeof kKeys[0];
constexpr int kVolumes = 5, kDelay = 7;
std::atomic<int> pending[kCount]; // the value + 1, 0 none
std::atomic<bool> dirty{ false };

// ---- diagnostics ----

struct Memory {
    long rss = -1, peak = -1, anon = -1, file = -1, shared = -1; // KiB
};

Memory ReadMemory() {
    Memory m;
    std::ifstream status("/proc/self/status");
    for (std::string line; std::getline(status, line);) {
        std::sscanf(line.c_str(), "VmRSS: %ld", &m.rss);
        std::sscanf(line.c_str(), "VmHWM: %ld", &m.peak);
        std::sscanf(line.c_str(), "RssAnon: %ld", &m.anon);
        std::sscanf(line.c_str(), "RssFile: %ld", &m.file);
        std::sscanf(line.c_str(), "RssShmem: %ld", &m.shared);
    }
    return m;
}

long long BootSeconds() {
    timespec ts{};
    return clock_gettime(CLOCK_BOOTTIME, &ts) == 0 ? ts.tv_sec : -1;
}
long long startSeconds = -1;

int ThermalStatus() {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    auto activity = env != nullptr ? static_cast<jobject>(SDL_GetAndroidActivity()) : nullptr;
    if (activity == nullptr) return -1;
    jclass type = env->GetObjectClass(activity);
    jmethodID method = env->GetMethodID(type, "thermalStatus", "()I");
    int status = method != nullptr ? env->CallIntMethod(activity, method) : -1;
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        status = -1;
    }
    env->DeleteLocalRef(type);
    env->DeleteLocalRef(activity);
    return status;
}

// Session length, memory and heat, for the report and for each slowdown
std::string Session() {
    // Android PowerManager.THERMAL_STATUS_*
    constexpr const char* kThermal[] = { "none", "light", "moderate", "severe", "critical", "emergency", "shutdown" };
    const Memory m = ReadMemory();
    const long long now = BootSeconds();
    const int thermal = ThermalStatus();
    char text[320];
    std::snprintf(text, sizeof text,
                  " session_s %lld rss_kib %ld peak_rss_kib %ld anon_kib %ld file_kib %ld shared_kib %ld gpu_items %u "
                  "gpu_kib %llu thermal %s",
                  startSeconds >= 0 && now >= startSeconds ? now - startSeconds : -1, m.rss, m.peak, m.anon, m.file, m.shared,
                  DsTiming::textureCount.load(), static_cast<unsigned long long>(DsTiming::textureBytes.load() / 1024),
                  thermal >= 0 && thermal < 7 ? kThermal[thermal] : "unknown");
    return text;
}

fs::path EventLog() {
    const char* files = SDL_GetAndroidExternalStoragePath();
    if (files == nullptr) files = SDL_GetAndroidInternalStoragePath();
    return files != nullptr ? fs::path(files) / "ds-events.log" : fs::path();
}

// Two files of at most 32 KiB, so the log cannot grow
void Append(const fs::path& path, const std::string& line) {
    if (path.empty() || line.size() > 1536) return;
    std::error_code ec;
    const auto size = fs::file_size(path, ec);
    if (!ec && size + line.size() + 32 > 32768) {
        fs::rename(path, path.string() + ".1", ec);
        if (ec) return;
    }
    const auto now = std::time(nullptr);
    std::tm local{};
    char stamp[32] = {};
    if (localtime_r(&now, &local) != nullptr) std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", &local);
    std::ofstream(path, std::ios::app) << stamp << ' ' << line << '\n';
}
} // namespace

// Android drops stdout and stderr. They go to the system log line by line (adb logcat -s diaulos), and slowdowns, sound
// faults and a crash's stack into the event log.
void Ds::StartLog() {
    static int ends[2];
    if (pipe(ends) != 0) return;
    startSeconds = BootSeconds();
    setvbuf(stdout, nullptr, _IOLBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    dup2(ends[1], 1);
    dup2(ends[1], 2);
    std::thread([path = EventLog()] {
        char buffer[1024];
        std::string line;
        bool crashed = false;
        for (ssize_t n; (n = read(ends[0], buffer, sizeof buffer)) > 0;) {
            for (ssize_t i = 0; i < n; ++i) {
                if (buffer[i] != '\n') {
                    line += buffer[i];
                    continue;
                }
                crashed = crashed || line.rfind("*** crash", 0) == 0;
                if (!crashed && line.rfind("[ds-audio] pacing ", 0) == 0) line += Session();
                __android_log_write(ANDROID_LOG_INFO, "diaulos", line.c_str());
                if (crashed || line.rfind("[ds-audio] ", 0) == 0) Append(path, line);
                line.clear();
            }
        }
    }).detach();
}

std::string Ds::DiagnosticText(std::string (*redact)(const std::string&)) {
    std::string text = "\n[ds-mem] now" + Session() + "\n";
    const auto path = EventLog();
    for (const auto& name : { path.string() + ".1", path.string() }) {
        std::ifstream log(name, std::ios::binary);
        const std::string body((std::istreambuf_iterator<char>(log)), std::istreambuf_iterator<char>());
        if (!body.empty()) text += "\nSound, pacing and crashes:\n" + redact(body);
    }
    return text;
}

void DiaulosDsGameFrame(double taskMs, int skipped, uint64_t tick, double lagMs) {
    if (Port_Speed() != 1.0) return;
    static DsAudio::FrameHealth health;
    char line[1024];
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    if (health.sample(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(now).count()), tick,
                      skipped != 0, taskMs, lagMs, line, sizeof line, [] {
                          int64_t period = 0, vblank = 0;
                          if (!Port_DisplayVblank(&period, &vblank) || period <= 0 || Port_SteadyNs() - vblank > 250000000) return 0.0;
                          return 1e9 / static_cast<double>(period);
                      })) {
        fprintf(stderr, "%s\n", line);
    }
}

void DiaulosDsAudioFault(int fault, uint64_t tick, int rate, double gapMs, double queuedMs, double targetMs, double ratio) {
    static constexpr const char* kNames[DS_AUDIO_FAULTS] = { "init", "open", "empty", "backlog", "gap", "queue", "submit", "resume", "fifo" };
    static DsAudio::Limit limits[DS_AUDIO_FAULTS]; // (audio_out.cpp holds its lock)
    if (!limits[fault].allow(SDL_GetTicksNS())) return;
    fprintf(stderr, "[ds-audio] %s count %u VI %llu Hz %d gap_ms %.1f queued_ms %.1f target_ms %.1f ratio %.5f\n", kNames[fault],
            limits[fault].count, static_cast<unsigned long long>(tick), rate, gapMs, queuedMs, targetMs, ratio);
}

void DiaulosDsPump(void) {
    DiaulosDsSaveMiniRecords();
    if (!dirty.exchange(false)) return;
    for (int i = 0; i < kCount; ++i) {
        const int change = pending[i].exchange(0);
        if (change != 0) CVarSetInteger(kKeys[i], change - 1);
    }
    Port::ApplySoundSettings();
    DiaulosDsReadSettings();
    CVarSave();
}

extern "C" JNIEXPORT void JNICALL Java_io_github_exusxt_diaulosds_DiaulosDsActivity_lifecycle(JNIEnv*, jclass, jboolean resumed,
                                                                                            jfloat hz) {
    char line[1024];
    if (DsAudio::lifecycle(resumed, hz, line, sizeof line)) fprintf(stderr, "%s\n", line);
}

#define DS_JNI(name) Java_io_github_exusxt_diaulosds_PanelTools_##name

extern "C" JNIEXPORT void JNICALL DS_JNI(change)(JNIEnv*, jclass, jint key, jint value) {
    if (key < 0 || key >= kCount || value < 0 || value > (key < kVolumes ? 100 : key == kDelay ? 2 : 1)) return;
    pending[key] = value + 1;
    dirty = true;
}

extern "C" JNIEXPORT jintArray JNICALL DS_JNI(settings)(JNIEnv* env, jclass) {
    const Port::SoundSettings s = Port::GetSoundSettings();
    jint values[kCount] = { s.master, s.music, s.effects, s.voices, s.gameBoy, s.on, s.muteInBackground, s.delay, DiaulosDsOled() };
    for (int i = 0; i < kCount; ++i) {
        const int change = pending[i];
        if (change != 0) values[i] = change - 1;
    }
    jintArray result = env->NewIntArray(kCount);
    if (result != nullptr) env->SetIntArrayRegion(result, 0, kCount, values);
    return result;
}

// [game pictures per second, memory in MiB], -1 unknown. Asked once a second while the tab is open.
extern "C" JNIEXPORT jintArray JNICALL DS_JNI(metrics)(JNIEnv* env, jclass) {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(now).count();
    jint values[2] = { -1, -1 };
    {
        std::lock_guard<std::mutex> guard(DsAudio::snapshotLock);
        const auto& w = DsAudio::latest;
        if (w.seconds > 0 && ns - static_cast<int64_t>(w.endNs) < 2000000000LL) values[0] = static_cast<jint>(w.drawn / w.seconds + .5);
    }
    const long rss = ReadMemory().rss;
    if (rss >= 0) values[1] = static_cast<jint>(rss / 1024);
    jintArray result = env->NewIntArray(2);
    if (result != nullptr) env->SetIntArrayRegion(result, 0, 2, values);
    return result;
}

// The same report as the launcher's Export diagnostics; its file is removed once read
extern "C" JNIEXPORT jbyteArray JNICALL DS_JNI(report)(JNIEnv* env, jclass) {
    std::string path, error;
    if (!Port::ExportLauncherDiagnostics(fs::u8path(Ship::Context::GetAppDirectoryPath()), PORT_BUILD_VERSION, "OpenGL ES",
                                         "OpenGL ES", path, error)) return nullptr;
    std::string body;
    {
        std::ifstream file(fs::u8path(path), std::ios::binary);
        body.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    }
    std::error_code ec;
    fs::remove(fs::u8path(path), ec);
    jbyteArray result = env->NewByteArray(static_cast<jsize>(body.size()));
    if (result != nullptr) env->SetByteArrayRegion(result, 0, static_cast<jsize>(body.size()), reinterpret_cast<const jbyte*>(body.data()));
    return result;
}
