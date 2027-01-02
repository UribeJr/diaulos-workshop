# Diaulos Workshop

A standalone, unofficial Android port of Pokémon Stadium 2 with a custom Pokémon team workshop, built on [Diaulos DS](https://github.com/exusxt/diaulos-ds) and [Diaulos](https://github.com/team-hippodrome/diaulos).

**Build your own team. Save your builds. Take them into the arena.**

## Download

[**Diaulos Workshop releases — signed Android APK**](https://github.com/UribeJr/diaulos-workshop/releases)

Requires Android 10 or newer (ARM64) and your own supported 64 MiB big-endian `.z64` ROM of Pokémon Stadium 2 (USA or European English). No ROM or game save is included.

The full ARM64 compile, record-validation tests, APK signature and package verification passed. Workshop was opened successfully on a physical Retroid in 0.1.0. The new handheld layout still needs device verification; this is an alpha release. Workshop installs independently of Diaulos DS.

## Pokémon Workshop

- Build Pokémon from all 251 Gen 1 and Gen 2 species.
- Set level, nickname, moves, held item, friendship, DVs and stat experience. Moves use a searchable A–Z picker.
- A redesigned Workshop settings menu separates Display, Team Builder, Battle Guide, Game Rules and Files & Updates.
- Natural training is the default (ordinary 7/8 DVs, zero bonus Stat Exp and friendship 70). Perfect training is an explicit option. Use the shiny shortcut for Gen 2-compatible DVs. Existing presets stay intact.
- Save up to 40 named teams, each with up to six members, locally in Workshop.
- Load teams directly into the native Stadium team-selection screen. The game validates cup eligibility, including species, level, moves and items.

Your original Game Boy and Stadium saves are not edited by Workshop. Presets are stored separately; the upstream backup workflow has not yet been verified to include Workshop presets.

## Getting started

1. Install the Workshop APK and open the app.
2. Select your own supported Stadium 2 ROM.
3. Enable **One screen** and **Team building**; turn **Touch controller** off for full-size gameplay on a handheld. Turn it on only if you need the split virtual-controller layout. For dual screens, turn One screen off.
4. Enter a non-Challenge Cup and tap the small **Workshop** shortcut when the team-selection screen is ready. **Panel** opens the optional companion overlay; **Close** hides it without resizing the game.
5. Create a named team and save your builds. With the current party empty, choose **Load into cup** and confirm your selections in-game.

For a first playtest, use eligible species, legal moves and no held items. Close and reopen the app to check that the named team persists, then load it and reach a battle.

Challenge Cup retains the original assigned teams.

## Documentation

- [Workshop guide, build and testing instructions](WORKSHOP.md)
- [Upstream Android guide](docs/DIAULOS_DS.md) (describes the original Diaulos DS settings; Workshop defaults differ)
- [Report a Workshop issue](https://github.com/UribeJr/diaulos-workshop/issues/new). Include your device, app version, steps, and a diagnostics report if possible. Do not attach ROMs or private saves.

## Credits and license

Workshop is an independent fork based on [Diaulos DS v0.1.8](https://github.com/exusxt/diaulos-ds/tree/a1e8cb8), by exusxt, which builds on [Diaulos by Team Hippodrome](https://github.com/team-hippodrome/diaulos), libultraship, and the pokestadiumgs decompilation community. Please support those projects. The [original Diaulos DS README](https://github.com/exusxt/diaulos-ds/blob/a1e8cb8/README.md) remains available upstream; its downloads and issue links refer to that separate project.

Original license notices and attribution are retained. See [LICENSE](LICENSE). This project is not affiliated with Nintendo, Game Freak, Creatures, or The Pokémon Company.
