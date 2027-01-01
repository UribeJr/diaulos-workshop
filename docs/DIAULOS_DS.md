# Diaulos DS for Android

Diaulos DS adds the second screen of devices such as the AYN Thor to Diaulos. It installs as `io.github.exusxt.diaulosds` beside Diaulos and keeps its own settings and saves.

## Settings

Launcher home screen, **Diaulos DS**.

| Setting | Saved as | Default |
| --- | --- | --- |
| Lower screen | `gDS.Panel` | on |
| Touch controller | `gDS.Touch` | off |
| One screen | `gDS.Split` | off |
| OLED black | `gDS.Oled` | off |
| Opponent info | `gDS.Foe` | on |
| Animated HP bars | `gDS.Animate` | on |
| Move details | `gDS.Details` | on |
| Effectiveness | `gDS.Matchup` | off |
| Stat changes | `gDS.Stages` | on |
| Battle advice | `gDS.BattleAdvice` | off |
| Pokédex and type chart | `gDS.Dex` | on |
| All rental Pokémon | upstream's `gEnhancements.UberRentals` | off |
| Prime Cup with four leagues | `gDS.PrimeCup` | off |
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
- **Blocked moves** are always shown, without a switch. A move under Disable is struck through and marked, and so are the other three during Encore. They cannot be tapped, but a long press still shows their details. When no move can be chosen at all, the reason stands below the moves. With Bide, in a hold that costs the turn (a battle rule), under Encore on a move that is used up or disabled, and with no PP left, the game waits: **Continue** or **Struggle** goes on, or you switch. While recharging, during Rollout or a rampage such as Thrash, with Rage or a hold under the older battle rules, and in the second turn of a move such as Fly, it goes on by itself. A Pokémon that is asleep or frozen can still choose, as in the game, since it may wake or use Snore or Sleep Talk.
- While your Pokémon is held by Mean Look, Wrap and the like, the others are marked as unable to come in.
- **Pokédex**: all 251 Pokémon with search, favorites, base stats, weaknesses, a comparison and a button that follows the opponent. **Type chart**: 17 types, 18 when a battle rule adds Fairy. Species names come from the game in its text language. The tabs appear once the game has started. **♪** plays the cry, **Auto** plays it for every entry that opens.
- **Team helper**: the battle order screen shows whom each of your Pokémon is strong (▲) or weak (▼) against. Strong means the best own move does at least twice as well as the opponent's best type does in return. Tap an opponent for its weaknesses and each Pokémon's best move. Moves whose damage does not follow their type are left out of ▲ and ▼. With more than three to choose from, stars mark the suggested three within the level limit, and **★1** the one to begin with. They come from the battle calculation described under [Team building](#team-building), with the moves, stats and items of both sides.
- **Tools**: volumes, sound delay (applies at the next start), OLED black, pictures per second, memory and the diagnostics report.
- Battle order screen: tap the Pokémon in the order they should fight. **B** and **A** on the lower screen answer the question that follows, **L** takes the last pick back.

The controller keeps working at all times.

## Touch controller and one screen

**Touch controller** adds a tab with every button and the stick. Battles and the other pages keep their own tabs. Every press lasts at least 70 ms, so a short tap is not lost. Port 1 gets both the touch controller and a real one.

**One screen** is read when the game starts. The lower screen's pages and the controller then stand around the picture, beside or below it, whichever leaves it larger. The picture keeps the chosen shape, 4:3 or 16:9, and the second screen is not used. The layouts are in `PadKeys.java` and `SplitPlan.java`, tested by `tools/test_ds_touch.py`.

## Mini-games

While a mini-game runs, the lower screen shows its instructions in the game's own words, the score of all four, the time left and the record. Percent stands for the way to the goal in Pichu's and Togepi's games, nine laps for the one in Donphan's. In tournaments the coins are there too. With the controller there are only the buttons this game uses.

- The record counts for human players: points, hearts, ring-outs or eggs at the end of a round. In Pichu's, Togepi's and Donphan's games it is the time to the goal, pauses left out.
- Records also count while the lower screen is off. They are saved as `gDS.Record.Mini1` to `Mini12`, in the order of the list in `panel.h`.
- `mini_games.c` only reads each game's own state, so the games stay as they are. `tools/test_ds_mini_records.cpp` checks the records.

## Backup of everything

**Back up everything** on the Diaulos DS page writes one JSON file: the settings with the records, the save with the files beside it (colors, memory, Prime Cup leagues and so on), the Game Boy saves, mappings of controllers and the Pokédex favorites. ROMs are not in it.

**Restore everything** asks first. The saves go to a new folder `saves/restored-<n>`, the earlier saves and a copy of the earlier settings stay. The renderer and the ROMs of this install stay as well. A Game Boy save is used only with its own cartridge. The app closes afterwards. The code is in `backup.cpp`, tested by `tools/test_ds_backup.py`.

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

## Battle advice

With **Battle advice** on, a gold frame and ★ mark the best choice while you give your order in a battle against the computer: a move, or the Pokémon to switch to. If a switch is better, the best move still has a pale ☆. After one of yours fainted, ★ shows who should follow. If both fainted at once, nobody knows yet whom the opponent sends in, so any it may still have counts. It is only a hint. The question after a KO of the opponent stays with the team helper.

- Every usable move and every possible switch is played to the end up to 2000 times from the battle as it stands. The one that wins most is the advice. Only when two are close, what is left of both teams decides, and how long it takes. Of attacks that are as good as equal, the one that looks strongest by itself is taken.
- A move that does no damage has to be clearly better than the best attack. Moves that can do nothing now, such as a status move on an opponent that has a status already, and healing above five sixths of the HP are left out while there is another choice.
- HP, status, PP, stat changes, items, weather, Substitute, screens, Spikes, Perish Song, Future Sight, Encore, Disable and holds count. A switch gives the opponent a free turn, which counts too, and it has to be clearly better, so the advice does not go back and forth.
- As for the team suggestion, the opponent's moves and stats go into the calculation but are never shown. Which Pokémon it has brought, what it chooses this turn and how long sleep, confusion, Disable or Encore last are not used.
- The calculation is simplified. The opponent does not switch by itself. Metronome, Mirror Move, Mimic, Sketch, Conversion, Spite, Foresight, Mean Look, Bide, Beat Up and Mist count as doing nothing, so they are hardly ever recommended. Changed battle rules count only where they change the types or a hold.
- There is no advice while your Pokémon is locked into a move, in Metronome Mode and between two players.

Measured with the real trainers of the Little, Poké and Prime Cup and the castle against random rental teams, three against three, in the same simplified model, so as a comparison and not as a promise for the game: always the strongest move won 40 % of 692 battles, the move that looks best in itself 42 %, the advice 55 %. It switched in about one of 19 turns. Against an opponent that always uses its strongest move it was 44, 48 and 57 %, against one that also switches 40, 41 and 55 %.

`BattleAdvice.java` compares the options and knows nothing about the game's rules. Those are in `Duel.java`. `BattleHints.java` reads what `Fight()` in `src/port/ds/battle.c` fills. Tested by `tools/test_ds_battle_advice.py`.

## Switch after a KO

In battles of one player against the computer. The question is the game's own command bar: A stays in, B opens the party, L returns. The match timers wait. The computer's Pokémon comes in first, then yours. The advice needs **Next opponent** and **Team helper** and is only a hint. Recorded battles hold the switch, but upstream's builds cannot replay such a recording correctly. The code is in `src/port/ds/ko.c` and `ko_notice.cpp`.

## Prime Cup with four leagues

With the switch on, the Prime Cup opens the ball classes like the Poké Cup: Poké, Great, Ultra and Master Ball, each with eight trainers of this app at level 100. The rules stay the Prime Cup's. Winning a league opens the next one, separately for both rounds. In round 2 the teams return with higher stats, and the last trainer brings three other legendary Pokémon.

The trainers use the game's classes, pictures and battle lines; their names and greetings are in `translation/port.csv`. Every move is one the Pokémon can learn in the game. Team suggestion, team helper and battle advice read the new teams like the game's.

The leagues won are kept in `<save>.primecup` beside the save, which is never touched. So they do not count as the game's own Prime Cup, which the Rival asks for: that one is there with the switch off. With the switch on, the badge on the cup list stands for all four leagues. A cup that was suspended goes on as it was begun, whatever the switch says.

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

- `src/port/ds/`: `battle.c` (the game's state, commands), `catalog.c` (Pokédex data), `team_entry.c` and `team_link.cpp` (Team building), `prime_cup.c` (Prime Cup with four leagues), `mini_games.c`, `mini.cpp` and `mini_records.h` (mini-games), `backup.cpp` (one file with everything), `rated.h` (a Pokémon for the battle calculation), `panel.cpp` (settings, JNI), `services.cpp` (release check, Recompa), `tools.cpp` (Tools tab, event log), `launcher_page.inl` (launcher page)
- `android/app/src/main/java/io/github/exusxt/diaulosds/`: the lower screen
- `cmake/DiaulosDS.cmake` (also changes copies of two Fast3D files in the build tree: texture memory and timing), `recompa.json`, `build.sh`, `.github/workflows/diaulos-ds-release.yml`

The hooks in upstream files are found with `grep -rn "DiaulosDs\|ds/panel.h\|ds/prime_cup.h\|DiaulosDS" src game CMakeLists.txt`.

After an upstream merge, update `diaulosBaseVersion` and `diaulosBaseCommit` in `android/gradle.properties`.

## Building

`./build.sh` builds, signs and checks the APK and puts it into `apk/`. `JOBS=6 ./build.sh` uses more compile jobs. `./build.sh --check` only checks the signing key.

The key is in `signierung/` (`release.p12`, `password`, `cert.sha256`), which git ignores. Keep a backup: Android accepts updates only with the same key.

The release workflow makes a draft only. It needs the repository secrets `DIAULOS_DS_KEYSTORE_BASE64` and `DIAULOS_DS_KEYSTORE_PASSWORD`.
