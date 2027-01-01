# Diaulos DS for Android

Diaulos DS adds the second screen of devices such as the AYN Thor to Diaulos. It installs as `io.github.exusxt.diaulosds` beside Diaulos and keeps its own settings and saves.

## Settings

Launcher home screen, **Diaulos DS**.

| Setting | Saved as | Default |
| --- | --- | --- |
| Lower screen | `gDS.Panel` | on |
| OLED black | `gDS.Oled` | off |
| Opponent info | `gDS.Foe` | on |
| Animated HP bars | `gDS.Animate` | on |
| Move details | `gDS.Details` | on |
| Effectiveness | `gDS.Matchup` | off |
| Stat changes | `gDS.Stages` | on |
| Pokédex and type chart | `gDS.Dex` | on |
| All rental Pokémon | upstream's `gEnhancements.UberRentals` | off |
| Switch after KO | `gDS.KoSwitch` | off |
| Next opponent | `gDS.KoNext` | off |
| Team helper | `gDS.Team` | off |
| Team building | `gDS.Pick` | off |
| Team suggestion (only with Team building) | `gDS.Advice` | off |
| Created Pokémon (only with Team suggestion) | `gDS.Create` | off |
| Tools tab | `gDS.Tools` | off |
| Automatic update check | `gDS.AutoUpdate` | off |

The page also backs up and restores the save, checks GitHub for a newer release and takes the ROM from Recompa when that app is installed.

## Lower screen

- Outside battle: clock, session time, ROM and the text language or the loaded language ROM.
- In battle: tap a move to use it. Tap a Pokémon to select it and tap it again to send it in. A choice the game does not allow at that moment cannot be tapped.
- Hold a move to read its type, power, accuracy and description. Letting go closes the page without using the move.
- **Effectiveness** uses the game's own type function, so battle rules such as Fairy, Foresight and changed types count. Status moves and fixed damage show nothing unless the opponent is immune to the damage.
- Stat changes show both sides as they were when you last chose. They do not move while a turn plays out.
- **Pokédex**: all 251 Pokémon with search, favorites, base stats, weaknesses, a comparison and a button that follows the opponent. **Type chart**: 17 types, 18 when a battle rule adds Fairy. Species names come from the game in its text language. The tabs appear once the game has started. **♪** plays the cry, **Auto** plays it for every entry that opens.
- **Team helper**: the battle order screen shows whom each of your Pokémon is strong (▲) or weak (▼) against. Strong means the best own move does at least twice as well as the opponent's best type does in return. Tap an opponent for its weaknesses and each Pokémon's best move. Moves whose damage does not follow their type are left out of ▲ and ▼. With more than three to choose from, stars mark the suggested three within the level limit, and **★1** the one to begin with. They come from the battle calculation described under [Team building](#team-building), with the moves, stats and items of both sides.
- **Tools**: volumes, sound delay (applies at the next start), OLED black, pictures per second, memory and the diagnostics report.
- Battle order screen: tap the Pokémon in the order they should fight. **B** and **A** on the lower screen answer the question that follows, **L** takes the last pick back.

The controller keeps working at all times.

## Team building

While you enter or register a team, the first tab of the lower screen shows the Pokémon the cup allows: rentals, party and boxes. Player 1 only.

- Tap a Pokémon to pick it and tap it again, or its place in the row on top, to take it out. **Done** goes on as Start does. When the game asks something, its buttons are on the lower screen.
- **Suggestion** appears with **Team suggestion** switched on. It proposes six for the chosen cup, ball and round, from your own Pokémon, the rentals or both. **Another one** leaves out the three the current team relies on most. **Use this team** replaces your picks. Nothing is registered until you confirm it in the game.
- **Created** appears with **Created Pokémon** switched on: every rental of the cup once more, with four good moves it can learn (upstream's sets of **Easy rentals**), the highest DVs, Stat Exp. and happiness, and an item no one else in the team holds. The calculation leaves that item out. The cup's rules for species, levels and items still apply; Mewtwo, Mew, Lugia, Ho-Oh and Celebi are among them only where the cup rents them out, by itself or with **All rental Pokémon**. The Game Boy save is never written. A registered team is stored in the Stadium save like any other.
- There is a suggestion for the Little, Poké and Prime Cup, the Gym Leader Castle and the Rival. In the Challenge Cup the game hands out the teams.
- The app calculates battles: every candidate fights every opponent with the real stats, moves and held items of both, including status, stat changes, critical hits and accuracy. The team is the one whose best three do well against all trainers in a row. PP, weather, Substitute, trapping and copied moves are left out, and the computer may play differently, so it is a hint and no promise.
- The trainer numbers: green wins at least 65 % of the calculated battles, yellow at least 35 %, red fewer. ▲ counts the trainers a Pokémon is one of the best three against. The hard balls and Round 2 stay hard with rentals.
- In the Gym Leader Castle the opponents have the level of your highest Pokémon, at least 50, and Lance follows the Elite Four with the same team. Both are part of the calculation.
- An item the cup bans, or one that another member already holds, is taken off for the entry.
- The game's own pick of three before each battle stays as it is.

The calculation is in `Duel.java`, the search for a team in `TeamBuilder.java`. `tools/test_ds_team_builder.py` checks both.

## Switch after a KO

In battles of one player against the computer. The question is the game's own command bar: A stays in, B opens the party, L returns. The match timers wait. The computer's Pokémon comes in first, then yours. The advice needs **Next opponent** and **Team helper** and is only a hint. Recorded battles hold the switch, but upstream's builds cannot replay such a recording correctly. The code is in `src/port/ds/ko.c` and `ko_notice.cpp`.

## Diagnostics

The Tools tab and the launcher's **Files & help** export the same report. Slowdowns, sound faults and crashes are kept in `ds-events.log` in the app's files, two files of at most 32 KiB. `adb logcat -s diaulos` shows the game's messages.

## Recompa

`recompa.json` describes the app and its ROM. It is also inside the APK. A ROM that Recompa sends when it opens Diaulos DS is taken only while no working ROM is set. **Pick with Recompa** replaces the current one.

The five language ROMs are optional files there (`language-es`, `-jp`, `-de`, `-fr`, `-it`). Those Recompa sends are checked and added to the launcher's **Language** page; the chosen language stays. Only on the first start, before the language question, the one in the system's language is chosen. For a missing one the page has a **Recompa** button, which also chooses it.

Language ROMs, also those picked with **Load language ROM**, are kept in `language-roms/` in the app's files, 64 MiB each, one of each language. The game finds their announcers there.

Recompa only hands over files that its catalog lists for Diaulos DS, and only to an app with the signature it knows. **Open page** on the Diaulos DS page opens the app's page in Recompa. It appears once Recompa has opened the app.

## Rental Pokémon

The game's rental tables were read from the USA ROM. The numbers are the Pokémon each table has.

| Table | Level | Pokémon | Missing |
| --- | --- | --- | --- |
| Little Cup | 5 | 86 | nothing the rules allow |
| Round 1 | 100 | 246 | Mewtwo, Mew, Lugia, Ho-Oh, Celebi |
| Prime Cup round 2 | 100 | 248 | Mewtwo, Lugia, Ho-Oh |
| Poké Cup | 50 | 246 | the same five, which the cup's rules ban |

**All rental Pokémon** adds the missing ones wherever the rules allow them. The table a mode uses depends on its rules.

## Where the code is

Our code is kept in its own files, so upstream merges stay small:

- `src/port/ds/`: `battle.c` (the game's state, commands), `catalog.c` (Pokédex data), `team_entry.c` and `team_link.cpp` (Team building), `rated.h` (a Pokémon for the battle calculation), `panel.cpp` (settings, JNI), `services.cpp` (release check, Recompa), `tools.cpp` (Tools tab, event log), `launcher_page.inl` (launcher page)
- `android/app/src/main/java/io/github/exusxt/diaulosds/`: the lower screen
- `cmake/DiaulosDS.cmake` (also changes copies of two Fast3D files in the build tree: texture memory and timing), `recompa.json`, `build.sh`, `.github/workflows/diaulos-ds-release.yml`

The hooks in upstream files are found with `grep -rn "DiaulosDs\|ds/panel.h\|DiaulosDS" src game CMakeLists.txt`.

After an upstream merge, update `diaulosBaseVersion` and `diaulosBaseCommit` in `android/gradle.properties`.

## Building

`./build.sh` builds, signs and checks the APK and puts it into `apk/`. `JOBS=6 ./build.sh` uses more compile jobs. `./build.sh --check` only checks the signing key.

The key is in `signierung/` (`release.p12`, `password`, `cert.sha256`), which git ignores. Keep a backup: Android accepts updates only with the same key.

The release workflow makes a draft only. It needs the repository secrets `DIAULOS_DS_KEYSTORE_BASE64` and `DIAULOS_DS_KEYSTORE_PASSWORD`.
