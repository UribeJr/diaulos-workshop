    // Diaulos DS: the launcher's page for the lower screen, part of the class LauncherWindow (launcher.cpp, Android only)
    static constexpr int kPageDS = 20;

    // The home page's button; the row above it leaves the room
    void DsHomeButton(float x, float y, float w, float h) {
        if (Button("Diaulos DS", x, y, w, h, gFonts.game)) GoToPage(kPageDS);
    }

    // ---- what Android hands over ----

    bool mDsStarted = false;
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
        for (const Ds::RecompaRom& rom : Ds::TakeRecompaRoms()) DsImportRom(s, rom);
        std::string release;
        if (!Ds::TakeRelease(release)) return;
        const char* title = "Diaulos DS";
        if (release == "=") {
            DsMessage(title, Tr("No newer release available."));
        } else if (release == "-") {
            DsMessage(title, Tr("Could not check GitHub. Try again later."));
        } else if (DsConfirm(title, TrF("Diaulos DS {0} is available.", release), Tr("Open page"))) {
            SDL_OpenURL(("https://github.com/exusxt/diaulos-ds/releases/tag/" + release).c_str());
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

    // A ROM that Recompa sends whenever it opens the app never replaces a working one, and is not copied for nothing.
    void DsImportRom(State& s, const Ds::RecompaRom& rom) {
        if (!rom.asked && CheckRom(s.rom).empty()) return;
        std::string error;
        const std::string imported = rom.uri.empty() ? "" : ImportPicked(rom.uri, error);
        if (!imported.empty()) {
            error = CheckRom(imported);
            if (error.empty()) {
                s.rom = imported;
                Store(s);
                mCheckFresh = false;
                return;
            }
            std::error_code ec;
            fs::remove(fs::u8path(imported), ec);
            fs::remove(fs::u8path(imported).parent_path(), ec); // (its own folder, removed only when empty)
        }
        fprintf(stderr, "[recompa] ROM not taken: %s\n", error.c_str());
        if (rom.asked) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Tr("Could not import selected file"),
                                     error.empty() ? Tr("Recompa did not hand over a ROM. Load it yourself instead.") : error.c_str(),
                                     MainWindow());
        }
    }

    void DsRecompaButton(float x, float y, float w, float h) {
        if (Ds::RecompaInstalled() && Button(Tr("Pick with Recompa"), x, y, w, h)) Ds::RequestRecompa();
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
        row(Tr("Pokédex and type chart"), "gDS.Dex", true,
            Tr("Two tabs on the lower screen: all 251 Pokémon with base stats and weaknesses, and the type chart. Both "
               "follow the battle rules."));
        // Upstream's Uber rentals (Enhancements > Gameplay), the same setting: the five are all that the game's rental
        // tables leave out. The Poke Cup's rules ban them, and the Little Cup already rents all it allows.
        const int c = choose(Tr("All rental Pokémon"), "ds-rentals", Port_Enh_UberRentalsEnabled() != 0,
            Tr("Mewtwo, Mew, Lugia, Ho-Oh and Celebi can be rented wherever the rules allow them. The game already rents "
               "out all others. The same switch as Uber rentals."));
        if (c >= 0) Port_Enh_SetUberRentalsEnabled(c == 0);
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
        row(Tr("Team building"), "gDS.Pick", false,
            Tr("While you enter or register a team: pick your six by touch, from the rentals and your own Pokémon."));
        if (CVarGetInteger("gDS.Pick", 0)) {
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
        row(Tr("Automatic update check"), "gDS.AutoUpdate", false,
            Tr("Asks GitHub for a newer release when the launcher opens, at most once a day. Nothing is installed by itself."));
        ImGui::BeginDisabled(Ds::CheckingRelease());
        if (action(Tr("Updates"), Ds::CheckingRelease() ? Tr("Checking GitHub...") : Tr("Check for updates"), "", cx)) {
            Ds::CheckRelease(false);
        }
        ImGui::EndDisabled();
        ry += 52;
        if (Ds::RecompaInstalled()) {
            if (action("ROM", Tr("Pick with Recompa"), Tr("Takes the ROM from the Recompa app."), cx)) Ds::RequestRecompa();
            ry += 52;
        }
        return ry;
    }
