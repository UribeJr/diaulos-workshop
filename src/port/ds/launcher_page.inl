    // Diaulos DS: the launcher's page for the lower screen, part of the class LauncherWindow (launcher.cpp, Android only)
    static constexpr int kPageDS = 20;

    // The home page's button; the row above it leaves the room
    void DsHomeButton(float x, float y, float w, float h) {
        if (Button("Diaulos DS", x, y, w, h, gFonts.game)) GoToPage(kPageDS);
    }

    // ---- what Android hands over ----

    bool mDsStarted = false;
    std::string mDsLanguageSeen; // the language ROM DsKeepPickedLanguage looked at
    std::string mPack;    // a backup of everything picked with "Restore everything"
    std::string mRestore; // a save picked with "Restore save", imported as a file of its own

    static bool DsConfirm(const char* title, const std::string& message, const char* accept) {
        const SDL_MessageBoxButtonData buttons[] = { { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, Tr("Cancel") },
                                                     { 0, 1, accept } };
        SDL_MessageBoxData box{};
        box.window = MainWindow();
        box.title = title;
        box.message = message.c_str();
        box.buttons = buttons;
        box.numbuttons = 2;
        int choice = 0;
        return SDL_ShowMessageBox(&box, &choice) && choice == 1;
    }

    static void DsMessage(const char* title, const std::string& message) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title, message.c_str(), MainWindow());
    }

    // Every frame of the launcher
    void DsFrame(State& s) {
        if (!mDsStarted) {
            mDsStarted = true;
            if (CVarGetInteger("gDS.AutoUpdate", 0)) Ds::CheckRelease(true);
        }
        {
            std::lock_guard<std::mutex> guard(gPickLock);
            if (gPickTarget != nullptr || !gPickExportSource.empty()) return; // (a file picker is open)
        }
        if (!mRestore.empty()) DsRestore(s);
        if (!mPack.empty()) DsRestorePack(s);
        DsKeepPickedLanguage(s);
        Ds::RecompaFile file;
        if (Ds::TakeRecompaFile(file)) DsImport(s, file); // (one a frame, each is 64 MiB)
        std::string release;
        if (!Ds::TakeRelease(release)) return;
        const char* title = "Diaulos DS";
        if (release == "=") {
            DsMessage(title, Tr("No newer release available."));
        } else if (release == "-") {
            DsMessage(title, Tr("Could not check GitHub. Try again later."));
        } else if (DsConfirm(title, TrF("Diaulos DS {0} is available.", release), Tr("Open page"))) {
            SDL_OpenURL(("https://github.com/UribeJr/diaulos-workshop/releases/tag/" + release).c_str());
        }
    }

    // The active save changes only after the player's yes. The one before stays where it is.
    void DsRestore(State& s) {
        const std::string copy = std::exchange(mRestore, {});
        if (DsConfirm(Tr("Restore save"), TrF("Use {0} as the active save? The previous file is kept.", FileName(copy)),
                      Tr("Restore save"))) {
            s.save = copy;
            Store(s);
            mCheckFresh = false;
            DsMessage(Tr("Restore save"), TrF("Active save: {0}", FileName(copy)));
        } else if (copy != s.save) {
            std::error_code ec;
            fs::remove(fs::u8path(copy), ec);
        }
    }

    // The config on disk is replaced while this process still has the old settings, so it ends right after, without the
    // Store() of a normal exit; the next start reads the new ones.
    void DsRestorePack(State& s) {
        const std::string file = std::exchange(mPack, {});
        const char* title = Tr("Restore everything");
        const auto directory = fs::u8path(Ship::Context::GetAppDirectoryPath());
        DsBackup::Pack pack;
        std::string error;
        std::error_code ec;
        const bool readable = DsBackup::Read(fs::u8path(file), pack, error);
        const fs::path folder = fs::u8path(file).parent_path(); // (the copy, in its own folder: ImportPicked)
        if (folder.parent_path().lexically_normal() == (directory / "imported").lexically_normal()) {
            fs::remove(fs::u8path(file), ec);
            fs::remove(folder, ec); // (only when empty)
        }
        if (readable) {
            if (!DsConfirm(title, TrF("Backup from {0} with {1} saves. Replace all settings and use its saves? Your current "
                                      "saves are kept as files. Diaulos DS closes afterwards.", pack.created, pack.SaveCount()),
                           title)) {
                return;
            }
            Store(s); // (the copy of the earlier config is complete)
            if (DsBackup::Restore(pack, directory, error)) {
                if (pack.hasFavorites) DexFavorites(&pack.favorites);
                DsMessage(title, Tr("Everything is restored. Diaulos DS closes now. ROMs are not in the backup: after a new "
                                    "install, load them again."));
                fflush(nullptr);
                _exit(0);
            }
        }
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, error.c_str(), MainWindow());
    }

    // Recompa sends its ROMs whenever it opens the app. Those never replace a working one, and are not copied for nothing.
    void DsImport(State& s, const Ds::RecompaFile& file) {
        const std::string code = file.asset.rfind("language-", 0) == 0 ? file.asset.substr(9) : "";
        if (!file.asked && (code.empty() ? CheckRom(s.rom).empty() : DsHasLanguage(s, code))) return;
        std::string error;
        const std::string imported = file.uri.empty() ? "" : ImportPicked(file.uri, error);
        if (!imported.empty()) {
            if (code.empty()) {
                error = CheckRom(imported);
                if (error.empty()) s.rom = imported;
            } else if (code != Port::IdentifyLanguageRom(imported)) {
                error = Tr("Unknown language ROM. Select another file.");
            } else if (const std::string kept = DsKeepLanguageRom(imported, code); kept.empty()) {
                error = Tr("Could not copy the complete selected file into the app's files.");
            } else if (file.asked || (!s.languagePrompted && s.languageRom.empty() && s.textLanguage.empty() &&
                                      code == Port::SystemLanguage())) { // (or the first start, in the system's language)
                s.languageRom = kept;
            }
            if (error.empty()) {
                Store(s);
                mCheckFresh = false;
                DsLanguagesChanged(s);
                return;
            }
            std::error_code ec;
            fs::remove(fs::u8path(imported), ec);
            fs::remove(fs::u8path(imported).parent_path(), ec); // (its own folder, removed only when empty)
        }
        fprintf(stderr, "[recompa] %s not taken: %s %s\n", file.asset.c_str(), file.error.c_str(), error.c_str());
        if (!file.asked) return;
        if (error.empty()) {
            error = file.error == "unknown_port" || file.error == "unknown_asset"
                        ? Tr("Recompa does not list this file for Diaulos DS yet. Load it yourself instead.")
                        : Tr("Recompa did not hand over a ROM. Load it yourself instead.");
        }
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Tr("Could not import selected file"), error.c_str(), MainWindow());
    }

    // ---- language ROMs: every import is a copy in a folder of its own, where the search beside the US ROM does not find
    // it. They are kept together in Port::LanguageRomFolder(), one of each language. ----

    static bool DsHasLanguage(const State& s, const std::string& code) {
        const auto roms = Port::FindLanguageRomsBeside(s.rom);
        return std::any_of(roms.begin(), roms.end(), [&](const auto& rom) { return rom.first == code; });
    }

    // Moves the checked language ROM `path` there; its new path, "" when that failed
    static std::string DsKeepLanguageRom(const std::string& path, const std::string& code) {
        const fs::path from = fs::u8path(path), folder = fs::u8path(Port::LanguageRomFolder()), to = folder / (code + ".z64");
        std::error_code ec;
        fs::create_directories(folder, ec);
        fs::rename(from, to, ec); // (one already there is the same dump)
        if (ec) return "";
        fs::remove(from.parent_path(), ec); // (only when empty)
        return Port::PathUtf8(to);
    }

    // One picked with "Load language ROM" is kept there too, so it can be chosen again and brings its announcer
    void DsKeepPickedLanguage(State& s) {
        if (s.languageRom.empty() || s.languageRom == mDsLanguageSeen) return;
        mDsLanguageSeen = s.languageRom;
        const fs::path imports = fs::u8path(Ship::Context::GetPathRelativeToAppDirectory("imported")).lexically_normal();
        if (fs::u8path(s.languageRom).parent_path().parent_path().lexically_normal() != imports) return;
        const std::string code = LanguageRomCode(s.languageRom);
        const std::string kept = code.empty() ? "" : DsKeepLanguageRom(s.languageRom, code);
        if (kept.empty()) return;
        s.languageRom = mDsLanguageSeen = kept;
        Store(s);
        DsLanguagesChanged(s);
    }

    void DsLanguagesChanged(const State& s) {
        mRomsBeside = Port::FindLanguageRomsBeside(s.rom);
        mAnnouncerFrame = -2; // (the Sound page looks again)
    }

    // The Language page's row: a button for each language ROM, which asks Recompa for one that is not there
    void DsLanguageRoms(State& s) {
        int i = 0;
        for (const char* code : { "es", "jp", "de", "fr", "it" }) {
            const auto rom = std::find_if(mRomsBeside.begin(), mRomsBeside.end(), [&](const auto& r) { return r.first == code; });
            const bool here = rom != mRomsBeside.end();
            if (!here && !Ds::RecompaInstalled()) continue;
            const bool selected = here && s.languageRom == rom->second;
            if (selected) mDefaultFocus = (int)mNavItems.size();
            const std::string name = LanguageName(code, Port::LauncherLanguage());
            if (ColorButton(((here ? name : "Recompa: " + name) + "##rom-" + code).c_str(), 24 + i * 184, 320, 172, 48,
                            selected ? Theme::green : here ? Theme::button : Theme::card, Theme::buttonHover)) {
                if (here) {
                    s.languageRom = rom->second;
                    mChanged = true;
                } else {
                    Ds::RequestRecompa(std::string("language-") + code);
                }
            }
            ++i;
        }
    }

    void DsRecompaButton(float x, float y, float w, float h) {
        if (Ds::RecompaInstalled() && Button(Tr("Pick with Recompa"), x, y, w, h)) Ds::RequestRecompa("rom");
    }

    void DsPage() {
        const float x = 16, y = 62, w = DesignW() - 32, h = 366;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        PanelTitle(x, y, x + w - 108, "DIAULOS DS", Tr("The second screen below the game."));
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) GoToPage(kPageHome);
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));
        BeginScroll("diaulos-ds", x, y + 46, w, h - 50);
        EndScroll(DsRows(x + 14, y + 60, x + 190, x + 370, x + w - 20) + 4);
        mDefaultFocus = 2; // the first setting (0: the header's Files & help, 1: Done)
        if (Button(Tr("Back"), 16, 444, 160, 48, gFonts.game)) GoToPage(kPageHome);
    }

    // The settings; returns the design y under the last one
    float DsRows(float lx, float ry, float cx, float tx, float right) {
        const auto choose = [&](const char* name, const char* id, bool on, const char* hint) {
            const float nameH = Hint(lx, ry + 5, cx - lx - 8, 40, name, Theme::text, gFonts.body);
            const float hintH = Hint(tx, ry + 1, right - tx, 88, hint);
            const int c = Choice(id, { Tr("On"), Tr("Off") }, on ? 0 : 1, cx, ry);
            ry += std::max({ 52.0f, nameH + 14, hintH + 14 });
            return c;
        };
        const auto row = [&](const char* name, const char* cvar, bool standard, const char* hint) {
            const int c = choose(name, cvar, CVarGetInteger(cvar, standard) != 0, hint);
            if (c < 0) return;
            CVarSetInteger(cvar, c == 0);
            CVarSave();
            DiaulosDsReadSettings();
        };
        row(Tr("Lower screen"), "gDS.Panel", true,
            Tr("Shows your team, its moves and the opponent on the second screen and takes touches there. Sending in "
               "another Pokémon needs a second tap."));
        row(Tr("Touch controller"), "gDS.Touch", false,
            Tr("A tab on the lower screen with every button and the stick. Battles and the other pages keep their own tabs."));
        row(Tr("One screen"), "gDS.Split", true,
            Tr("Once the game runs, the lower screen's pages and a touch controller stand around its picture. The second screen "
               "is not used then."));
        row(Tr("OLED black"), "gDS.Oled", false, Tr("A black background for the lower screen, with outlined cards."));
        row(Tr("Opponent info"), "gDS.Foe", true,
            Tr("The opposing Pokémon's name, level, types, HP bar and status above your team."));
        row(Tr("Animated HP bars"), "gDS.Animate", true, Tr("HP bars run to their new value instead of jumping."));
        row(Tr("Move details"), "gDS.Details", true,
            Tr("Hold a move on the lower screen to read its type, power, accuracy and description."));
        row(Tr("Effectiveness"), "gDS.Matchup", false,
            Tr("Each move shows how well its type works against the opponent, by the battle rules you chose."));
        row(Tr("Stat changes"), "gDS.Stages", true,
            Tr("Raised and lowered stats of both Pokémon, as they are when you choose."));
        row(Tr("Battle advice"), "gDS.BattleAdvice", false,
            Tr("While you choose in a battle against the computer: a star marks the move that helps most right now, or "
               "the Pokémon to switch to when that is clearly better. A hint, no promise."));
        row(Tr("Pokédex and type chart"), "gDS.Dex", true,
            Tr("Two tabs on the lower screen: all 251 Pokémon with base stats and weaknesses, and the type chart. Both "
               "follow the battle rules."));
        // Upstream's Uber rentals (Enhancements > Gameplay), the same setting: the five are all that the game's rental
        // tables leave out. The Poke Cup's rules ban them, and the Little Cup already rents all it allows.
        const int c = choose(Tr("All rental Pokémon"), "ds-rentals", Port_Enh_UberRentalsEnabled() != 0,
            Tr("Mewtwo, Mew, Lugia, Ho-Oh and Celebi can be rented wherever the rules allow them. The game already rents "
               "out all others. The same switch as Uber rentals."));
        if (c >= 0) Port_Enh_SetUberRentalsEnabled(c == 0);
        row(Tr("Prime Cup with four leagues"), "gDS.PrimeCup", false,
            Tr("The Prime Cup gets the Poké, Great, Ultra and Master Ball, each with eight new trainers. Its progress is kept "
               "apart from the save; the Rival still asks for the game's own Prime Cup, which is there with this off."));
        row(Tr("Switch after KO"), "gDS.KoSwitch", false,
            Tr("When the computer has to replace a fainted Pokémon, you may switch first: BATTLE stays in, POKéMON opens "
               "your team. The match timers wait."));
        if (CVarGetInteger("gDS.KoSwitch", 0)) {
            row(Tr("Next opponent"), "gDS.KoNext", false,
                Tr("Names the computer's next Pokémon before you choose. With the team helper on, the lower screen also "
                   "suggests whether to switch."));
        }
        row(Tr("Team helper"), "gDS.Team", false,
            Tr("On the battle order screen: who is strong or weak against whom. Tap an opponent for its weaknesses and your "
               "best moves. A star marks the suggested three, 1 the one to begin with."));
        row(Tr("Team building"), "gDS.Pick", true,
            Tr("While you enter or register a team: pick your six by touch, from the rentals and your own Pokémon."));
        if (CVarGetInteger("gDS.Pick", 1)) {
            row(Tr("Team suggestion"), "gDS.Advice", false,
                Tr("Suggests six for the cup, ball and round, for the Gym Leader Castle and the Rival. Calculated from the "
                   "opponents' real moves, stats and items."));
            if (CVarGetInteger("gDS.Advice", 0)) {
                row(Tr("Created Pokémon"), "gDS.Create", false,
                    Tr("Adds Pokémon the app creates to the list and the suggestion: the cup's rentals with good moves they "
                       "can learn, the highest regular stats and an item each. Far stronger than the rentals."));
            }
        }
        row(Tr("Tools tab"), "gDS.Tools", false,
            Tr("A tab on the lower screen with volumes, sound delay, frame rate, memory and the diagnostics report."));

        const float wide = 172;
        const auto action = [&](const char* name, const char* button, const char* hint, float left) {
            if (left == cx) {
                Hint(lx, ry + 5, cx - lx - 8, 40, name, Theme::text, gFonts.body);
                Hint(cx + 2 * (wide + 10), ry + 1, right - cx - 2 * (wide + 10), 88, hint);
            }
            return Button(button, left, ry, wide, 34);
        };
        State& s = *mState;
        if (action(Tr("Save file"), Tr("Back up save"), Tr("Restoring asks first and keeps the previous file."), cx)) {
            std::string path, error;
            if (Port::ExportStadiumSave(fs::u8path(s.save), fs::u8path(Ship::Context::GetAppDirectoryPath()), path, error)) {
                OfferExport(path);
            } else {
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Tr("Back up save"), error.c_str(), MainWindow());
            }
        }
        if (action("", Tr("Restore save"), "", cx + wide + 10)) Pick(&mRestore, false, kSaveFilter, 2, "", true);
        ry += 60;
        if (action(Tr("Everything"), Tr("Back up everything"),
                   Tr("All settings, saves, records and Pokédex favorites in one file, for a new install. ROMs are not included."),
                   cx)) {
            std::string path, error;
            Store(s);
            if (DsBackup::Create(fs::u8path(Ship::Context::GetAppDirectoryPath()), DexFavorites(), path, error)) {
                OfferExport(path);
            } else {
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Tr("Back up everything"), error.c_str(), MainWindow());
            }
        }
        if (action("", Tr("Restore everything"), "", cx + wide + 10)) Pick(&mPack, false, kBackupFilter, 2);
        ry += 72;
        row(Tr("Automatic update check"), "gDS.AutoUpdate", false,
            Tr("Asks GitHub for a newer release when the launcher opens, at most once a day. Nothing is installed by itself."));
        ImGui::BeginDisabled(Ds::CheckingRelease());
        if (action(Tr("Updates"), Ds::CheckingRelease() ? Tr("Checking GitHub...") : Tr("Check for updates"), "", cx)) {
            Ds::CheckRelease(false);
        }
        ImGui::EndDisabled();
        ry += 52;
        if (Ds::RecompaInstalled()) {
            if (action("Recompa", Tr("Pick with Recompa"), Tr("Takes the ROM from the Recompa app."), cx)) {
                Ds::RequestRecompa("rom");
            }
            if (Ds::RecompaListed() && action("", Tr("Open page"), "", cx + wide + 10)) Ds::OpenRecompa();
            ry += 52;
        }
        return ry;
    }
