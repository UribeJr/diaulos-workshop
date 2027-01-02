# Diaulos Workshop

A standalone, unofficial Android port of Pokémon Stadium 2 with a custom Pokémon team workshop, built on [Diaulos DS](https://github.com/exusxt/diaulos-ds) and [Diaulos](https://github.com/team-hippodrome/diaulos).

**Build your own team. Save your builds. Take them into the arena.**

## Download

[**Diaulos Workshop releases — signed Android APK**](https://github.com/UribeJr/diaulos-workshop/releases)

Requires Android 10 or newer (ARM64) and your own supported 64 MiB big-endian `.z64` ROM of Pokémon Stadium 2 (USA or European English). No ROM or game save is included.

The full ARM64 compile, record-validation tests, APK signature and package verification passed. Workshop was opened successfully on a physical Retroid in 0.1.0. The fullscreen handheld layout was positively playtested by a Retroid user in 0.1.1; the initial Team Lab and launcher editor were positively playtested in 0.2.0; the 0.3.0 skin needs physical device testing. This is an alpha release. Workshop installs independently of Diaulos DS.

## Pokémon Workshop

The Battle Club skin uses warm paper, cobalt and vermilion chrome, a custom arena emblem, and the Silkscreen typeface from PokéDev (SIL Open Font License, bundled notices in assets/fonts). The launcher separates the arena, Team Vault and settings; the Workshop uses horizontal sprite-led party plates and a focused trainer card.

- Build Pokémon from all 251 Gen 1 and Gen 2 species.
- Team Vault is available from the launcher and in-game Workshop. The full-screen Team Lab shows six slots, type badges, calculated stats, defensive and damaging-move type coverage, and advisory cup checks.
- Set level, nickname, moves, held item, friendship, DVs and stat experience. The move browser searches A–Z, filters by type or level-up moves and shows stock Gen II power, accuracy and PP. Stadium remains the definitive legality check.
- Pre-game editing uses the existing Gen II save editor reference data; held items start with the game’s suggested set and expand as permitted items are seen in-game. Pokémon icons are read directly from your selected supported ROM in the launcher or during play and cached locally, never shipped in the APK.
- A redesigned Workshop settings menu separates Display, Team Builder, Battle Guide, Game Rules and Files & Updates.
- Natural training is the default (ordinary 7/8 DVs, zero bonus Stat Exp and friendship 70). Perfect training is an explicit option. Use the shiny shortcut for Gen 2-compatible DVs. Existing presets stay intact.
- Save up to 40 named teams, each with up to six members, locally in Workshop.
- Load teams directly into the native Stadium team-selection screen. The game validates cup eligibility, including species, level, moves and items.

Your original Game Boy and Stadium saves are not edited by Workshop. Presets are stored separately; the upstream backup workflow has not yet been verified to include Workshop presets.

## Getting started

1. Install the Workshop APK and open the app.
2. Select your own supported Stadium 2 ROM.
3. Enable **One screen** and **Team building**; turn **Touch controller** off for full-size gameplay on a handheld. Turn it on only if you need the split virtual-controller layout. For dual screens, turn One screen off.
4. Optionally open **Team Workshop** from the launcher to create a team before playing. Disable Auto-play if necessary. Enter a non-Challenge Cup and tap the small **Workshop** shortcut when the team-selection screen is ready. **Panel** opens the optional companion overlay; **Close** hides it without resizing the game.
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

## Battle Tower

From the Battle Club launcher, open **Battle Tower**, choose a level cap (25, 50, 75 or 100), then **Start Climb**. From the title screen enter **White City → Stadium → Battle Tower**. The Tower has its own mode label and replaces no normal-game data; it uses the native eight-battle cup engine. Re-enter Battle Tower after each completed cup to continue at the next floor. Use the Workshop to load a legal saved squad (all Pokémon at or below the cap), then pick three per battle. Every five floors is a real Gym Leader Castle boss using the loaded ROM's trainer row: Falkner, Bugsy, Whitney, Morty, Chuck, Jasmine, Pryce, Clair, Lance and Red. Other floors rotate through native-engine challenger teams, scaling difficulty through 50. Beat Red at floor 50 for Tower Champion; keep climbing afterward.

A win checkpoints the next floor, a loss or draw resets the current streak, and the best, lifetime wins and boss milestones remain. Progress is separate per level cap and per Stadium save (`<save>.tower-25`, etc.); the normal Stadium Cup suspend slot and trophies aren't used. The current squad remains in the active run; after relaunch you select your squad again. Native art comes from the user's legally acquired ROM. [PokéDev reusable assets](docs/POKEDEV-ASSETS.md) document the original UI icon and typography provenance.

This alpha needs an actual-device battle playtest. Checkpoint logic is tested without a ROM; no game ROM or save is included.


## Orange Islands

Choose **Orange Islands → Play Orange League** in Workshop, then **White City → Gym Leader Castle**. The standalone island board displays the trainer portraits and five stages: Mikan (Cissy), Navel (Danny), Trovita (Rudy), Kumquat (Luana), and Pummelo (Drake). Bring a legal level-50 team from the Workshop Vault. Each of the four gym islands has two preliminary trainers followed by its leader; Drake is the finale (13 battles total). Defeat the leader to unlock the next island. Trainer battles use native Castle music; leaders use native Kanto leader music, and Drake uses Lance’s champion cue from the user’s ROM. The in-game screen replaces the stock Castle map with a dedicated archipelago scene; native battles/stages are reused with new island labels, authentic anime headshots and trainer rosters. Press A to open the dedicated island entrance before beginning its battle sequence. Press L on the island map (or Badges in the app launcher) to view the Palace of Victory, with four authentic badge sprites and the Winner’s Trophy unlocked by Drake’s defeat. The regular Castle remains unchanged when launching normally.

Tower and Orange records are independent sidecar files; the backup archive now includes these suffixes when the Stadium save exists. Keep your current installation and use an in-place update. The source-level tests and launcher smoke test are not a substitute for actual ROM gameplay; no game ROM is bundled; attributed low-resolution anime headshot crops are separate artwork. See [campaign notes](docs/ORANGE-ISLANDS.md).
