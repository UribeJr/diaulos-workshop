# <img src="docs/assets/mark.svg" width="40" height="40" alt="" align="absmiddle"> Diaulos DS for Android

Diaulos DS is an Android fork of [Diaulos](https://github.com/team-hippodrome/diaulos) for dual-screen handhelds such as the AYN Thor. Use the lower screen for battle controls, the Pokédex and the type chart, or play on one screen with the panel disabled.

**[Download the latest APK](https://github.com/exusxt/diaulos-ds/releases/latest)** for Android 10 or newer (ARM64). You need your own ROM. Its sister project for the first game is [Stadion DS](https://github.com/exusxt/stadion-ds).

> [!NOTE]
> **Playing on a single screen?** We recommend [the original Diaulos project](https://github.com/team-hippodrome/diaulos). Diaulos DS is designed for dual-screen handhelds.

[Android guide](docs/DIAULOS_DS.md) · [Changelog](docs/DIAULOS_DS_CHANGELOG.md)

| Battle controls | Team helper |
| --- | --- |
| ![Preview of the lower screen in battle with the team and four moves](docs/assets/preview/battle.png) | ![Preview of the team helper with both teams and three suggested Pokémon](docs/assets/preview/team-helper.png) |

| Team suggestion | Team building |
| --- | --- |
| ![Preview of a suggested team for the Poké Cup, Master Ball](docs/assets/preview/team-suggestion.png) | ![Preview of picking six Pokémon by touch](docs/assets/preview/team-building.png) |

| Pokédex | Type chart |
| --- | --- |
| ![Preview of a Pokédex entry with base stats and weaknesses](docs/assets/preview/pokedex.png) | ![Preview of the type chart](docs/assets/preview/types.png) |

| Created Pokémon |
| --- |
| ![Preview of a suggested team of created Pokémon for the Prime Cup, Round 2](docs/assets/preview/created-pokemon.png) |

*Previews with sample data, with the panel in German or English.*

## What this fork adds

The settings are on the launcher's **Diaulos DS** page.

- **Touch battle controls.** Choose moves with one tap, send in another Pokémon with two, and pick the battle order. The panel shows HP, status, PP, the opponent and stat changes. The controller keeps working at all times.
- **Move details.** Hold a move to read its type, power, accuracy and description.
- **Pokédex and type chart.** All 251 Pokémon with search, favorites, base stats, weaknesses, cries and a comparison.
- **Team helper** (off by default). Shows whom each of your Pokémon is strong or weak against, suggests three and marks the one to begin with.
- **Team building** (off by default). Pick your six by touch while you enter or register a team.
- **Team suggestion** (off by default, needs Team building). Suggests a team for the cup, ball and round, calculated with the real moves, stats and items of both sides.
- **Created Pokémon** (off by default, needs Team suggestion). Adds much stronger Pokémon than the rentals: good moves they can learn, the highest regular stats and an item each.
- **Switch after KO** (off by default). When the computer has to replace a fainted Pokémon, you may switch first. It can also name the next opponent and suggest whether to switch.
- **All rental Pokémon** (off by default). Adds the ones missing from the rental lists wherever the cup's rules allow them.
- **Extras.** Move effectiveness, OLED black and a Tools tab with volumes, frame rate and diagnostics, all off by default.
- **Launcher.** Back up and restore the save, check GitHub for updates and take a ROM prepared by Recompa.

See the [Android guide](docs/DIAULOS_DS.md) for every setting.

## Requirements

- Android 10 or newer on ARM64. Only the AYN Thor has been tested.
- Your own big-endian `.z64` ROM (64 MiB) of the US or the European English release. The checksums are in the [upstream section](#upstream-diaulos). ROMs in other languages can be added for their texts. No ROMs are included.

Diaulos DS installs as `io.github.exusxt.diaulosds` beside the original Diaulos. The two apps have separate saves, settings and imported files.

To update, install the new APK over the old one: saves and settings stay. Back up your save on the launcher's Diaulos DS page first.

To build it yourself, see [Building](docs/DIAULOS_DS.md#building).

---

# Upstream Diaulos

The following platform list, downloads and credits refer to the original project.

> diaulos (Δίαυλος, meaning "double pipe") - a **double-[stadion](https://github.com/team-hippodrome/stadion)** footrace of approximately 400 meters (1,300 feet) in the ancient Olympic Games.

Diaulos is a native PC and Android port of the sequel to an N64 game, built on a fork of [libultraship](https://github.com/team-hippodrome/libultraship) and our decomp [pokestadiumgs](https://github.com/team-hippodrome/pokestadiumgs). The game is now available to be played on:
- Windows (x64 and ARM64)
- macOS (Apple Silicon)
- Linux (x86_64 AppImage)
- Android (ARM64, Android 10 or newer)

To download the game, please see the [latest release](https://github.com/team-hippodrome/diaulos/releases/latest).

> **Note:** You must supply your own big-endian `.z64` ROM (64 MiB) of the US release (SHA-1: `d8343e69a7dc63b869cf6361d87cde64444281d3`) or the European English release (SHA-1: `f6a7e8146433a48bf101722e30bf86311a641f7b`) to play Diaulos. ROMs in other languages still require one of these to play the port but can be sideloaded to use their localizations.

<a href="https://quiverlauncher.com/apps/pokemon-stadium-2-diaulos">
  <img src="https://cdn.quiverlauncher.com/v1/badges/pokemon-stadium-2-diaulos/installs.svg" alt="Quiver Launcher installs" height="26" />
</a>

- [**Join our Discord server**](https://discord.com/invite/8EvuQxbxu8)
- [**Report an issue**](https://github.com/team-hippodrome/diaulos/issues/new/choose)
- [**Building Instructions**](docs/BUILDING.md)
- [**Setup, settings and troubleshooting**](docs/USAGE.md)

## Features
- Full Transfer Pak support with your own Game Boy ROMs and saves from any region, including the rare Korean Gold and Silver.
- Built-in Game Boy Tower and trading with cross-regional support.
- Local multiplayer for up to 4 players, with keyboard and controller mapping.
- Widescreen support.
- High internal resolutions, up to 2160p or your window's full size.
- Anti-aliasing.
- Frame interpolation for smooth motion.
- DirectX 11, OpenGL, Metal and Vulkan renderers.
- AI Translations in Korean and Portuguese. AI translation and official ROM-side-loading support for Spanish, Japanese, German, French, And Italian.
- A launcher that checks your ROM and save files, imports existing N64 saves and backs them up automatically.
- Continues in the Gym Leader Castle.
- Harder Vs Rival Fight.
- Mewtwo, Mew, Lugia, Ho-Oh, Celebi and Missingno as rentals.
- Easy rentals: an option that gives every rental Pokémon good moves.
- Level adjustment: an option that levels your Game Boy Pokémon to fit a cup when you enter it. Your save never changes.
- Stat Exp difficulty settings for rentals and COM trainers.
- Trainer Memory: have a record of what moves and held items opponent trainers have used.
- Move Queuing: Press Z during move animations to queue a move.
- Combo button: hold LZ in battle to pick moves and Pokémon with the face buttons instead of the C buttons.
- Hue editor to change your Pokemon's hue without changing its nickname or make it shiny without changing its DVs.
- Deeply Customizable Battle mechanics.
- Bug fixes.
- GSC-accurate Shiny colors.
- Mobile Stadium restored; with Pokemon Showdown replay support.
- Seeded Challenge Cup.
- More presents in Delibird's Delivery, five of them cut from the original game.
- Debug Menu Access.

## Acknowledgments
- The [decompilation contributors](https://github.com/team-hippodrome/pokestadiumgs).
- The [libultraship contributors](https://github.com/Kenix3/libultraship).
- [Harbour Masters](https://github.com/HarbourMasters) for the porting framework and tooling used by this project.

---

Part of the [R.A.I.D. (Retro AI Development) Community](https://discord.gg/tCpZzcFwv8)
