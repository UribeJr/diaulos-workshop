# Diaulos Workshop — 0.1.1 development
Independent Android project based on [Diaulos DS](https://github.com/exusxt/diaulos-ds) v0.1.8 (a1e8cb8), which is based on [Diaulos](https://github.com/team-hippodrome/diaulos). Original source and license notices retained. This unofficial port requires your own supported Stadium 2 ROM; no ROM or original game assets are distributed.

With **One screen** and **Team building** enabled and **Touch controller** off, the game keeps its full-size surface. Tap **Workshop** during eligible team selection, or **Panel** to open the companion overlay; close it without changing the game dimensions. Enable Touch controller for the previous split layout. New Pokémon start with level 50 clamped to the cup range, DVs 7/8/8/7 (derived HP DV 9), zero bonus Stat Exp and friendship 70; perfect training is optional. Existing builds are unchanged. Create/edit/save up to 40 named six-member presets, choose species, level, nickname, moves, held item, friendship, four DVs, and five stat experience values. A shiny shortcut applies Gen 2-compatible DVs. The saved teams are in private Android SharedPreferences; the original N64 and Game Boy saves are never edited by Workshop.

Load a team while the native selection screen is ready and the current party is empty. The native game thread validates species, levels, per-move legality, held items, and duplicate restrictions, converts values to compact native preset records, and builds the six via the existing team-selection functions. Entering/registering still uses the game's original cup rules; total level caps are checked in the game. Stored teams may be incompatible with a particular cup, in which case the slot/error is reported. Challenge Cup uses its original assigned teams.

## Testing
Build with JDK 21, Android SDK 36, NDK 29.0.14206865, CMake 3.31.6, recursive submodules. For a local test APK from a debug key: `cd android && ./gradlew -PlocalDebugSigning assembleRelease`. Use a stable dedicated release key for published builds. This fork has its own application ID `io.github.uribejr.diaulosworkshop`, independent storage, and versioning. Workshop was opened on a Retroid in 0.1.0. No new layout runtime verification is implied by a successful compile.

Pure C record tests: `cc -Wall -Wextra -Werror -std=c99 tools/test_workshop.c -o /tmp/test-workshop && /tmp/test-workshop`. Original upstream test suites remain.

## CI
Original upstream CI definitions are retained as documentation in docs/upstream-ci (inactive). Workshop has its own Android build workflow.
