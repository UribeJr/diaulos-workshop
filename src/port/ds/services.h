// Diaulos DS: what the launcher and the lower screen's Tools tab ask of Android: the release check, a ROM from the
// Recompa app, the sound settings and the diagnostics (services.cpp, tools.cpp). Android only.
#pragma once
#include <string>
#include <vector>

namespace Ds {
// ---- the release check (ReleaseCheck.java) ----
void CheckRelease(bool automatic); // an automatic check says nothing unless there is a newer release
bool CheckingRelease();
// Once after each check: the newer release's tag, "=" none is newer, "-" no answer. false: nothing to report
bool TakeRelease(std::string& result);

// ---- the ROM from the Recompa app (DiaulosDsActivity.java) ----
struct RecompaRom {
    std::string uri; // content://, empty if Recompa had none to give
    bool asked;      // with the launcher's button, not sent by Recompa when it opened the app
};
bool RecompaInstalled();
void RequestRecompa();
std::vector<RecompaRom> TakeRecompaRoms();

// ---- diagnostics (tools.cpp) ----
void StartLog(); // stderr goes to Android's log, and what the report needs into a file
std::string DiagnosticText(std::string (*redact)(const std::string&)); // added to the exported report
} // namespace Ds
