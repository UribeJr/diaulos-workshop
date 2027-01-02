// Diaulos DS: what the launcher and the lower screen's Tools tab ask of Android: the release check, ROMs from the
// Recompa app, the sound settings and the diagnostics (services.cpp, tools.cpp). Android only.
#pragma once
#include <string>
#include <vector>

namespace Ds {
// ---- the release check (ReleaseCheck.java) ----
void OpenWorkshop(const std::string& rom);
void CheckRelease(bool automatic); // an automatic check says nothing unless there is a newer release
bool CheckingRelease();
// Once after each check: the newer release's tag, "=" none is newer, "-" no answer. false: nothing to report
bool TakeRelease(std::string& result);

// ---- the ROMs from the Recompa app (DiaulosDsActivity.java) ----
struct RecompaFile {
    std::string asset; // its id in recompa.json: "rom", or "language-" and the language ROM's code
    std::string uri;   // content://, empty if Recompa had none to give
    std::string error; // why not (RecompaProtocol.ERROR_*), if Recompa said so
    bool asked;        // with a button of the launcher, not sent by Recompa when it opened the app
};
bool RecompaInstalled();
bool RecompaListed(); // the app's page in Recompa is known
void RequestRecompa(const std::string& asset);
void OpenRecompa(); // the app's page
bool TakeRecompaFile(RecompaFile& file); // the next one, false for none

// ---- diagnostics (tools.cpp) ----
void StartLog(); // stderr goes to Android's log, and what the report needs into a file
std::string DiagnosticText(std::string (*redact)(const std::string&)); // added to the exported report
} // namespace Ds
