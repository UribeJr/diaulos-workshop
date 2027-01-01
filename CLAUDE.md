# Diaulos DS

Android-only dual-screen fork of [Diaulos](https://github.com/team-hippodrome/diaulos) (native port of an N64 game's sequel), tested on the AYN Thor. The desktop code comes from upstream. Keep fork code in its own files and hook it into upstream files with one call, marked `// PORT: Diaulos DS`, so upstream merges stay easy.

Read only the section you need: `docs/DIAULOS_DS.md` (fork features, settings, building, releases), `docs/BUILDING.md` (toolchain, repository layout, vendored game), `docs/USAGE.md` (launcher and options for players).

## Where the fork's parts live

| Part | Files |
| --- | --- |
| Launcher page | `src/port/ds/launcher_page.inl`, part of the class in `src/port/launcher.cpp` (very long: grep for `Ds`) |
| Lower screen | `android/app/src/main/java/io/github/exusxt/diaulosds/`: `BattlePanel` (all pages and tabs), `Pokedex`, `DexIndex`, `PanelTools`, `SwitchConfirmation`, `TeamPanel`, `TeamHelper`, `TeamPick`, `TeamBuilder`, `Duel`, `BattleAdvice`, `BattleHints`; touch controller and one screen: `TouchPad`, `PadKeys`, `PanelLayout`, `SplitPlan`; mini-games: `MiniGames`, `MiniText` |
| Native side of the lower screen | `src/port/ds/panel.cpp`, `panel.h` (settings, JNI), `services.cpp` (Android, Recompa, update check), `tools.cpp` (Tools tab), `mini.cpp`, `team_link.cpp` |
| Game side, compiled with the decomp | `src/port/ds/battle.c`, `catalog.c` (once a picture: `DiaulosDsFrame`), `ko.c` (switch after a KO), `team_entry.c` (team building), `prime_cup.c` (four leagues), `mini_games.c` |
| Backup of everything | `src/port/ds/backup.cpp`; favorites through `DiaulosDsActivity.dexFavorites` |
| Diagnostics | `src/port/ds/audio_diagnostics.h`, `frame_timing.h`; the export is put together in `src/port/launcher_reliability.cpp` |
| Sources and Fast3D changes | `cmake/DiaulosDS.cmake`: a new C or C++ file has to be listed there; it also patches build-tree copies of two Fast3D files |
| Website (GitHub Pages) | `docs/index.html`, `docs/assets/` |
| Recompa manifest | `recompa.json`; its ROM hashes must match `src/port/rom_check.h` |

Find every hook in upstream's files: `grep -rn "DiaulosDs\|ds/panel.h\|ds/prime_cup.h\|DiaulosDS" src game CMakeLists.txt`

Settings are CVars named `gDS.*`, read by `DiaulosDsReadSettings`.

## Texts

- Launcher: the English text is the key, `Tr("…")` or `TrF("… {0}", x)`, with a row in `translation/launcher.csv` (eight languages).
- Lower screen: `Words.java`, in the order en, es, fr, de, it, pt, jp, ko. Names of Pokémon, moves and modes come from the game.
- Text the game itself shows: `translation/port.csv`.

## Checking without a full build

From the repository root:

```sh
python3 tools/text/check_launcher_text.py  # missing, unused and mismatched launcher texts
python3 tools/check_rules.py
python3 tools/test_ds_team_builder.py      # needs a JDK
python3 tools/test_ds_battle_advice.py     # needs a JDK
python3 tools/test_ds_touch.py             # needs a JDK
python3 tools/test_ds_backup.py            # needs clang++ or c++ and nlohmann-json; "skipped" means no compiler was found
c++ -std=c++17 -Isrc/port -Ihippodrome-utils/include tools/test_ds_mini_records.cpp -o /tmp/test-records && /tmp/test-records
```

With JDK 21 and the Android SDK (`sdk.dir=` in `android/local.properties`, versions in `android/app/build.gradle`):

```sh
android/gradlew -p android :app:compileReleaseJavaWithJavac     # Java only, no native build
```

Native files can be compiled one by one (the first one builds about 80 files it depends on). Configuring also applies every patch in `cmake/DiaulosDS.cmake` and stops if one no longer fits:

```sh
cmake -S . -B /tmp/ds -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 \
  -DANDROID_STL=c++_static -DCMAKE_TOOLCHAIN_FILE="$ANDROID_HOME/ndk/29.0.14206865/build/cmake/android.toolchain.cmake"
ninja -C /tmp/ds CMakeFiles/diaulos.dir/src/port/ds/panel.cpp.o           # C++ side
ninja -C /tmp/ds CMakeFiles/diaulos_game.dir/src/port/ds/mini_games.c.o   # game side
```

None of this replaces a test on the device. Say what was checked and what still needs one.

## Rules

- README, website and release notes do not name the original game: write "an N64 game", "its sequel" or "the game". Links, file names, mode names, `recompa.json` and code may.
- The maintainer builds the APK with `./build.sh` (signed, lands in `apk/`) and tests it on the AYN Thor. Do not start that build unasked, and do not call something tested on the device without that test. Publish only an APK that passed there.
- New behavior gets a switch. What changes the game or gives help in battle is off by default.
- Never change the player's 4:3 or widescreen choice.
- Every release also updates `README.md`, `docs/index.html` and `docs/DIAULOS_DS_CHANGELOG.md`, plus `diaulosDsVersion` and `diaulosDsVersionCode` in `android/gradle.properties`.
- Never commit ROMs, saves, extracted game data or anything from `signierung/`.

## Pitfalls

- Never edit `libultraship/` or `hippodrome-utils/` here. Renderer changes go into `cmake/DiaulosDS.cmake`. `git submodule update` silently undoes a submodule bump that is not committed yet: check `git status` first.
- JNI function names contain the package and class (`Java_io_github_exusxt_diaulosds_…`), so a native method needs the same name in Java and C++. A mismatch only shows at run time.
- The option bits in `PanelOptions.java` and the numbers in `MiniText.java` must match the enums in `src/port/ds/panel.h`. `MiniGames.java` reads `DsMiniGame` as plain numbers in the order of its fields.
- The functions in `panel.h` exist only on Android. What upstream's shared files call needs an empty inline version there for the other platforms.
- The game side and the lower screen run on different threads. Only the window's thread stores settings (`DiaulosDsPump`).
- Game memory: offsets in decomp comments are the N64's. Structures with pointers are larger here, so use the decomp's fields for those.
- The teams of the Prime Cup leagues are in `prime_cup.c`, the trainers' names and lines in `translation/port.csv`.
- The upstream workflows (`release.yml`, `nightly.yml`, `android.yml`) use another key and version scheme. This fork's is `diaulos-ds-release.yml`, which makes a draft only.
