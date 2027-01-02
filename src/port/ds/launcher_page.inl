    // Diaulos DS: the launcher's page for the lower screen, part of the class LauncherWindow (launcher.cpp, Android only)
    static constexpr int kPageDS = 20;
    int mDsCategory = 0;
    bool mClubSettingsOrigin = false;

    // The home page's button; the row above it leaves the room
    void DsHomeButton(float x, float y, float w, float h) {
        if (ColorButton("Settings", x, y, w, h, 0x344A61, 0x435D78, gFonts.game)) { mDsCategory=0; GoToPage(kPageDS); }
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
        const char* title = "Diaulos Workshop";
        if (release == "=") {
            DsMessage(title, Tr("No newer release available."));
        } else if (release == "-") {
            DsMessage(title, Tr("Could not check GitHub. Try again later."));
        } else if (DsConfirm(title, TrF("Diaulos Workshop {0} is available.", release), Tr("Open page"))) {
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
                                      "saves are kept as files. Diaulos Workshop closes afterwards.", pack.created, pack.SaveCount()),
                           title)) {
                return;
            }
            Store(s); // (the copy of the earlier config is complete)
            if (DsBackup::Restore(pack, directory, error)) {
                if (pack.hasFavorites) DexFavorites(&pack.favorites);
                DsMessage(title, Tr("Everything is restored. Diaulos Workshop closes now. ROMs are not in the backup: after a new "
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
        const float x=18,y=68,w=DesignW()-36,h=426,rail=216;
        ImDrawList* dl=ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x,y),P(x+rail,y+h),Hex(Theme::ink),5*mScale);
        Text(x+14,y+14,"SETTINGS",gFonts.title,Theme::paper);
        Text(x+15,y+42,"CHOOSE A CATEGORY",gFonts.small,Theme::sun);
        const char* tabs[]={"Display","Team builder","Battle guide","Game rules","Files & updates","Console"};
        for(int i=0;i<6;i++){
            bool selected=mDsCategory==i;
            if(ColorButton(tabs[i],x+12,y+66+i*48,rail-24,42,selected?0xB73538:Theme::blue,
                selected?0xCF5140:0x335E92,gFonts.game)){
                mDsCategory=i;mFocusReset=true;
            }
        }
        if(ColorButton("B  BACK",x+12,y+h-54,rail-24,40,0xE4E8DD,0xD4DACB,gFonts.game)){GoToPage(kPageHome);return;}
        const float px=x+rail+14,pw=w-rail-14;
        dl->AddRectFilled(P(px,y),P(px+pw,y+h),Hex(Theme::paper),5*mScale);
        dl->AddRect(P(px,y),P(px+pw,y+h),Hex(Theme::ink),5*mScale,0,2*mScale);
        Text(px+16,y+12,tabs[mDsCategory],gFonts.title,Theme::ink);
        dl->AddRectFilled(P(px+16,y+40),P(px+pw-16,y+43),Hex(Theme::coral));
        float scrollY=y+54;
        BeginScroll("workshop-settings-"+std::to_string(mDsCategory),px,scrollY,pw,h-60);
        EndScroll(DsRows(px+16,scrollY+6,px+pw-230,px+pw-20)+8);
        mDefaultFocus=1+mDsCategory;
    }

    // Separate categories, large touch targets, concise descriptions, and one state button per setting.
    float DsRows(float lx,float ry,float cx,float right) {
        ImDrawList* dl=ImGui::GetWindowDrawList();
        const auto choose=[&](const char* name,const char* id,bool on,const char* hint) {
            const float labelW=cx-lx-24;
            const std::string lines=Wrap(gFonts.body,labelW,hint);
            const float height=std::max(68.0f,40.0f+FontUnits(gFonts.body)*(1+std::count(lines.begin(),lines.end(),'\n')));
            dl->AddRectFilled(P(lx-4,ry),P(right,ry+height-6),Hex(Theme::card),4*mScale);
            dl->AddRect(P(lx-4,ry),P(right,ry+height-6),Hex(Theme::cardBorder),4*mScale);
            Fit(lx+10,ry+10,labelW,name,gFonts.game,Theme::text);
            Hint(lx+10,ry+32,labelW,height-34,hint,Theme::dim,gFonts.body);
            ImGui::PushID(id);
            bool pressed=ColorButton(on?Tr("On"):Tr("Off"),cx+30,ry+(height-42)/2,150,36,
                                      on?0x176A66:0xD6DAD2,on?0x237E77:Theme::buttonHover,gFonts.game);
            ImGui::PopID();
            ry+=height;
            return pressed?(on?1:0):-1;
        };
        const auto row=[&](const char* name,const char* cvar,bool standard,const char* hint) {
            const int c=choose(name,cvar,CVarGetInteger(cvar,standard)!=0,hint);
            if(c<0)return;
            CVarSetInteger(cvar,c==0);CVarSave();DiaulosDsReadSettings();
        };
        if(mDsCategory==0) {
            row("One screen","gDS.Split",true,"Full-size gameplay and a dismissible panel. Restart the game to apply.");
            row("Virtual controller","gDS.Touch",false,"On-screen buttons and split layout. Leave off on a Retroid with physical controls.");
            row("Second screen","gDS.Panel",true,"Show the companion on a separate display when One screen is off.");
            row("OLED black","gDS.Oled",false,"Pure black companion backdrop with high-contrast outlines.");
            row("Animated HP bars","gDS.Animate",true,"Smooth health changes in the companion panel.");
            return ry;
        }
        if(mDsCategory==1) {
            row("Team building & Workshop","gDS.Pick",true,"Build and save your own team from the team selection screen.");
            if(CVarGetInteger("gDS.Pick",1)) {
                row("Team suggestion","gDS.Advice",false,"Suggest a team for the current cup and opponents.");
                if(CVarGetInteger("gDS.Advice",0))
                    row("Created Pokémon","gDS.Create",false,"Upstream optimized rentals with max training and items. Not needed for natural Workshop builds.");
            }
            const int c=choose("All rental Pokémon","ds-rentals",Port_Enh_UberRentalsEnabled()!=0,
                "Add missing legendary rentals in cups where their species are allowed.");
            if(c>=0)Port_Enh_SetUberRentalsEnabled(c==0);
            return ry;
        }
        if(mDsCategory==2) {
            row("Opponent info","gDS.Foe",true,"Show name, level, typing, HP and status.");
            row("Move details","gDS.Details",true,"Hold a move to view power, accuracy and description.");
            row("Effectiveness","gDS.Matchup",false,"Show each move's type matchup against the opponent.");
            row("Stat changes","gDS.Stages",true,"Show stat increases and decreases for both Pokémon.");
            row("Battle advice","gDS.BattleAdvice",false,"Suggest the best move or switch against the computer.");
            row("Pokédex & type chart","gDS.Dex",true,"View species, stats, weaknesses and type charts.");
            row("Team helper","gDS.Team",false,"On the battle order screen, compare your team against opponents.");
            row("Tools tab","gDS.Tools",false,"View performance, audio settings and diagnostics.");
            return ry;
        }
        if(mDsCategory==3) {
            row("Prime Cup with four leagues","gDS.PrimeCup",false,"Add four leagues with new trainers. Progress remains separate from the original Cup.");
            row("Switch after KO","gDS.KoSwitch",false,"Choose whether to switch when the opponent must replace a fainted Pokémon.");
            if(CVarGetInteger("gDS.KoSwitch",0))
                row("Next opponent","gDS.KoNext",false,"Reveal the next opposing Pokémon before you decide whether to switch.");
            return ry;
        }

        if(mDsCategory==5){
            State& s=*mState;
            const float ww=right-lx-4,bw=(ww-10)/2;
            if(Button("Graphics",lx,ry,bw,52,gFonts.game))GoToPage(kPageGraphics);
            if(Button("Sound",lx+bw+10,ry,bw,52,gFonts.game))GoToPage(kPageSound);
            ry+=62;
            if(Button("Controls",lx,ry,bw,52,gFonts.game))GoToPage(kPageControls);
            if(Button("Enhancements",lx+bw+10,ry,bw,52,gFonts.game))GoToPage(kPageEnhancements);
            ry+=62;
            if(Button("Transfer Pak",lx,ry,bw,52,gFonts.game))GoToPage(kPageTransferPak);
            if(Button("Language",lx+bw+10,ry,bw,52,gFonts.game)){mRomsBeside=Port::FindLanguageRomsBeside(s.rom);GoToPage(kPageLanguage);}
            ry+=66;
            if(Check(Tr("Auto-play"),&s.autoPlay,lx,ry,bw))mChanged=true;
            if(Check(Tr("Debug"),&s.debug,lx+bw+10,ry,bw)){if(!s.debug){Port::ClearCheats();mCheatsLoaded=false;}mChanged=true;}
            return ry+48;
        }
        // Backup and update actions retain the original save and confirmation paths.
        const float wide=174;
        cx=lx+225;
        const auto action=[&](const char* name,const char* button,const char* hint,float left) {
            if(left==cx) {
                Fit(lx+8,ry+5,cx-lx-12,name,gFonts.game,Theme::text);
                Hint(lx+8,ry+38,right-lx-16,36,hint,Theme::dim,gFonts.body);
            }
            return Button(button,left,ry,wide,34,gFonts.body);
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
        ry += 79;
        if (action(Tr("Everything"), Tr("Back up everything"),
                   "Settings, Stadium and handheld saves, records and Pokédex favorites. Workshop presets not included.",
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
        ry += 84;
        cx=right-210;
        row(Tr("Automatic update check"), "gDS.AutoUpdate", false,
            Tr("Asks GitHub for a newer release when the launcher opens, at most once a day. Nothing is installed by itself."));
        cx=lx+225;
        ImGui::BeginDisabled(Ds::CheckingRelease());
        if (action(Tr("Updates"), Ds::CheckingRelease() ? Tr("Checking GitHub...") : Tr("Check for updates"), "", cx)) {
            Ds::CheckRelease(false);
        }
        ImGui::EndDisabled();
        ry += 72;
        if (Ds::RecompaInstalled()) {
            if (action("Recompa", Tr("Pick with Recompa"), Tr("Takes the ROM from the Recompa app."), cx)) {
                Ds::RequestRecompa("rom");
            }
            if (Ds::RecompaListed() && action("", Tr("Open page"), "", cx + wide + 10)) Ds::OpenRecompa();
            ry += 72;
        }
        return ry;
    }
