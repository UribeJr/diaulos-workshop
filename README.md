# <img src="docs/assets/mark.svg" width="40" height="40" alt="" align="absmiddle"> Diaulos DS for Android

<a href="https://recompa.app/port/diaulos-ds/"><img src="https://recompa.app/badge-en.svg" alt="Diaulos DS on Recompa" width="116" height="36"></a>

[Project website](https://exusxt.github.io/diaulos-ds/) · [Gameplay video](https://youtu.be/Xv6EqDzQoeU)

Diaulos DS is an Android fork of [Diaulos](https://github.com/team-hippodrome/diaulos), a native port of the sequel to an N64 game, for dual-screen handhelds such as the AYN Thor. Use the lower screen for battle controls, the Pokédex and the type chart, or play on one screen with the panel disabled or beside the game. Its sister project for the first game is [Stadion DS](https://github.com/exusxt/stadion-ds).

⭐ **Giving us a star on GitHub?** Please give one to [Diaulos by Team Hippodrome](https://github.com/team-hippodrome/diaulos) too. Without it, Diaulos DS most likely wouldn't exist.

> [!IMPORTANT]
> **Playing on a single screen?** We recommend [the original Diaulos project](https://github.com/team-hippodrome/diaulos). Diaulos DS is designed for dual-screen handhelds such as the AYN Thor. Since v0.1.8 it can also put the panel and a touch controller around the game on one screen, which has not been tested on phones yet.

[![Diaulos DS on the AYN Thor: the battle on the upper screen, the team and four moves on the lower one](docs/assets/thor/dual.png)](https://youtu.be/Xv6EqDzQoeU)

*Recorded on the AYN Thor with a German language ROM. [Watch the gameplay video](https://youtu.be/Xv6EqDzQoeU).*

### Dual-screen devices

| Device | Android | Status |
| --- | --- | --- |
| AYN Thor | 13 | Tested |
| Retroid Pocket Duo | 16 | Not tested yet |
| Retroid Pocket Duo Lite Plus | 16 | Not tested yet |
| Retroid Pocket Duo Lite | 15 | Not tested yet |
| AYANEO Pocket DS | 13 | Not tested yet |
| Anbernic RG DDS | 16 | Not tested yet |
| Anbernic RG DS | 14 | Not tested yet |
| ONEXSUGAR Sugar 1 | n/a | Not tested yet |

Other dual-screen devices with Android 10 or newer may work too. Tried one? Please [open an issue](https://github.com/exusxt/diaulos-ds/issues/new/choose) with your device, whether the lower screen and touch work, and how it runs. If something goes wrong, attach the report from **Files & help → Export diagnostics**. Please don't upload any ROMs.

## Download v0.1.8

Get Diaulos DS through [Recompa](https://recompa.app/port/diaulos-ds/), or use the signed APK below.

| Download | Use |
| --- | --- |
| [Signed Android APK](https://github.com/exusxt/diaulos-ds/releases/download/v0.1.8/Diaulos-DS-v0.1.8_Diaulos-v0.1.0-438fe68.apk) | Install on Android 10 or newer (ARM64). |

[Release notes](https://github.com/exusxt/diaulos-ds/releases/tag/v0.1.8) · [Changelog](docs/DIAULOS_DS_CHANGELOG.md) · [Android guide](docs/DIAULOS_DS.md)

1. Install the APK and open Diaulos DS.
2. Import your own 64 MiB big-endian `.z64` ROM of the US or the European English release. The checksums are in the [upstream section](#upstream-diaulos). ROMs in other languages can be added for their texts, but one of these two is always required. No ROMs are included.
3. Open the launcher's **Diaulos DS** page to choose what the lower screen shows, then start the game.

The separate application ID `io.github.exusxt.diaulosds` lets you keep upstream Diaulos installed. The two apps have separate saves, settings and imported files.

**Updating Diaulos DS?** Install the signed APK over your existing copy to keep your saves and settings.

## What’s new in v0.1.8

- **Prime Cup with four leagues.** The Prime Cup gets the Poké, Great, Ultra and Master Ball, each with eight new trainers and two rounds. Team suggestion, team helper and battle advice know the new teams. Your progress is kept apart from the save, and the game's own Prime Cup is still there with the switch off.
- **Play by touch.** A full controller on the lower screen, with the stick and every button. Turn on **Diaulos DS → Touch controller**.
- **One screen.** The lower screen's pages and the touch controller stand around the game's picture, for devices without a second screen. The picture keeps its 4:3 or widescreen shape. Turn on **Diaulos DS → One screen**. It has not been tested on phones yet.
- **Mini-games on the lower screen.** See the instructions, the time left and everyone's score in all twelve mini-games. The touch controller shows only the buttons you need.
- **Personal records.** Diaulos DS keeps your best result in each mini-game, which the game itself does not do.
- **One backup for everything.** **Back up everything** puts your settings, records, saves, Game Boy saves and Pokédex favorites in one file, and **Restore everything** brings them back after a new install. ROMs are not included.
- **Battle advice fix.** The ★ no longer stays away when every move wins just as surely.

The Prime Cup leagues, the touch controller and the one-screen mode are off by default.

| Touch controller | A mini-game |
| --- | --- |
| ![Illustration of the lower screen with a full touch controller](docs/assets/touch/controls.png) | ![Illustration of the lower screen in a mini-game with scores, record, time and two large buttons](docs/assets/touch/mini-game.png) |

| One screen | Prime Cup with four leagues |
| --- | --- |
| ![Illustration of the one-screen mode with a placeholder for the game picture, the panel and the touch controller](docs/assets/touch/one-screen.png) | ![Mock-up of the four balls of the Prime Cup and a new trainer's greeting](docs/assets/preview/prime-cup.png) |

*Illustrations with sample data. The Prime Cup picture is a mock-up, not a game screenshot.*

See the guide for [touch and one screen](docs/DIAULOS_DS.md#touch-controller-and-one-screen), [mini-games](docs/DIAULOS_DS.md#mini-games) and the [Prime Cup](docs/DIAULOS_DS.md#prime-cup-with-four-leagues).

### Known issue

In the Gym Leader Castle, the floor pattern can end at a straight edge when the camera is low. This only affects the picture, not the battle. The same happens in the unmodified Diaulos. We are looking for a fix.

## Added in v0.1.7

- **Battle advice.** During a battle against the computer, ★ on the lower screen marks the move that helps most right now, or the Pokémon to switch to when that is clearly better. It plays the rest of the battle many times from where it stands, with the current HP, status, PP, stat changes and weather. Turn it on with **Diaulos DS → Battle advice**. It is off by default and only a hint.
- **Blocked moves.** A move that Disable or Encore rules out is struck through and can no longer be tapped. The lower screen also says why your Pokémon cannot choose a move or switch, for example while it recharges or is held. This is always on.

| The best move | Time to switch | A blocked move |
| --- | --- | --- |
| ![Preview of the lower screen in battle with a star on Flamethrower](docs/assets/preview/advice-move.png) | ![Preview of the lower screen in battle recommending a switch to Blastoise](docs/assets/preview/advice-switch.png) | ![Preview of the lower screen in battle with Flamethrower struck through as blocked](docs/assets/preview/blocked-move.png) |

*Previews with sample data, with the panel in German.*

See the [battle advice guide](docs/DIAULOS_DS.md#battle-advice) for what it knows and how it decides.

## Added in v0.1.6

- **Language ROMs from Recompa.** Your Spanish, Japanese, German, French and Italian ROMs add the official text, signs and announcer. Diaulos DS takes those you prepared in Recompa, and the launcher's **Language** page can ask for a missing one. This works once the Recompa catalog lists the files for Diaulos DS.
- **Switch languages freely.** Loaded language ROMs stay in the list, and their announcers can be chosen under **Sound**.

## Added in v0.1.5

This was the first release.

- **Touch battle controls.** Choose moves with one tap, send in another Pokémon with two, and pick the battle order. The controller keeps working at all times.
- **Pokédex and type chart.** All 251 Pokémon with search, favorites, base stats, weaknesses, cries and a comparison.
- **Team helper.** Before a battle against the computer, see whom each of your Pokémon is strong or weak against. ★ suggests three, and **★1** marks the one to begin with.
- **Team building and suggestions.** Pick your six by touch, or get a team for the cup, ball and round. Suggestions come from calculated battles with the real moves, stats and items of both sides.
- **Created Pokémon.** Let Diaulos DS add much stronger Pokémon than the rentals, with good moves they can learn, the highest regular stats and an item each. The cup's rules still apply, and your Game Boy save is never changed.

| Battle controls | Team helper | Switch after KO |
| --- | --- | --- |
| ![The lower screen in battle with the team and four moves](docs/assets/thor/battle.png) | ![The team helper with both teams and three suggested Pokémon](docs/assets/thor/team-helper.png) | ![The next opponent, stay in or switch, and a suggestion](docs/assets/thor/switch.png) |

*From the gameplay video on the AYN Thor.*

| Pick your six | Get a suggested team | Or let Diaulos DS create them |
| --- | --- | --- |
| ![Preview of picking six Pokémon by touch](docs/assets/preview/team-building.png) | ![Preview of a suggested team for the Poké Cup, Master Ball](docs/assets/preview/team-suggestion.png) | ![Preview of a suggested team of created Pokémon for the Prime Cup, Round 2](docs/assets/preview/created-pokemon.png) |

*Previews with sample data, with the panel in German or English.*

[See the lower screen on the project website](https://exusxt.github.io/diaulos-ds/#preview). See the [team building guide](docs/DIAULOS_DS.md#team-building) for how teams are rated. A suggestion is a hint, no promise.

## Lower screen options

Open **Diaulos DS** on the launcher's home screen. Every option has its own switch. [Explore the options on the project website](https://exusxt.github.io/diaulos-ds/#plus).

| Option | Default | What it does |
| --- | --- | --- |
| **Lower screen** | On | Shows your team, its moves and the opponent on the second screen and takes touches there. |
| **Touch controller** | Off | Adds a tab with every button and the stick. Battles and the other pages keep their own tabs. |
| **One screen** | Off | Puts the lower screen's pages and a touch controller around the game's picture. The second screen is not used then. |
| **OLED black** | Off | A black background for the lower screen, with outlined cards. |
| **Opponent info** | On | The opponent's name, level, types, HP bar and status. |
| **Animated HP bars** | On | HP bars run to their new value instead of jumping. |
| **Move details** | On | Hold a move to read its type, power, accuracy and description. Letting go closes the page without using the move. |
| **Effectiveness** | Off | Shows how well each damaging move works against the opponent under the current battle rules. |
| **Stat changes** | On | Shows raised and lowered stats of both sides, as they are when you choose. |
| **Battle advice** | Off | In a battle against the computer, ★ marks the move that helps most this turn, or the Pokémon to switch to. |
| **Pokédex and type chart** | On | Adds both tabs to the lower screen. |
| **All rental Pokémon** | Off | Adds Mewtwo, Mew, Lugia, Ho-Oh and Celebi to the rentals wherever the rules allow them. The same switch as upstream's Uber rentals. |
| **Prime Cup with four leagues** | Off | Gives the Prime Cup the Poké, Great, Ultra and Master Ball, each with eight new trainers. The Rival still asks for the game's own Prime Cup, which is there with this off. |
| **Switch after KO** | Off | When the computer has to replace a fainted Pokémon, you may switch first. Press **A** to stay in or **B** to open your team. The match timers wait. |
| **Next opponent** | Off | Names the computer's next Pokémon before you choose. Needs **Switch after KO**. With **Team helper** on, the lower screen also suggests whether to switch. |
| **Team helper** | Off | Compares both teams on the battle order screen and suggests three. Tap an opponent for its weaknesses. |
| **Team building** | Off | Pick your six by touch while you enter or register a team, from the rentals and your own Pokémon. |
| **Team suggestion** | Off | Suggests six for the Little, Poké and Prime Cup, the Gym Leader Castle and the Rival. Needs **Team building**. |
| **Created Pokémon** | Off | Adds created Pokémon to the list and the suggestion. Needs **Team suggestion**. |
| **Tools tab** | Off | Volumes, sound delay, frame rate, memory and the diagnostics report on the lower screen. |
| **Automatic update check** | Off | Asks GitHub for a newer release when the launcher opens, at most once a day. Nothing is installed by itself. |

The panel follows the game's text language, in eight languages.

## Pokédex and type chart

Once the game has started, both tabs appear on the lower screen. **The game and battle timers keep running while you browse.**

| Pokédex | Type chart |
| --- | --- |
| ![Preview of a Pokédex entry with base stats and weaknesses](docs/assets/preview/pokedex.png) | ![Preview of the type chart](docs/assets/preview/types.png) |

- **Search.** Tap the search field, enter part of a name or a number, then tap **Results**. Tap **×** to clear the search.
- **Favorites.** Tap **☆** on an entry to save it. Tap the star beside the search field to show only favorites, and tap it again to see all.
- **Cries.** Tap **♪** to hear the cry once. **Auto** plays it for every entry you open.
- **Compare.** Tap **Compare** on an entry and pick a second Pokémon to see their base stats side by side.
- **Follow VS.** During a battle, keeps the entry on the active opponent. Tap it again to stop following.
- **Type chart.** Pick a type, then **Attack** to see how it fares against each defender or **Defense** to check incoming attacks. It has 17 types, 18 when a battle rule adds Fairy.

## Back up and restore

**Moving to a new install?** On the launcher's **Diaulos DS** page, choose **Back up everything** and store the file outside the app. It holds your settings, mini-game records, saves, Game Boy saves and Pokédex favorites. After the new install, choose **Restore everything**, pick the file and confirm. ROMs are not included, so choose yours again.

**Only the save?** Choose **Back up save** and store the file outside the app. To restore it, choose **Restore save**, pick the file and confirm. The previous file is kept. Game Boy saves are separate.

## Release details

- **Versions.** Diaulos DS v0.1.8 (Android versionCode 9) is based on [Diaulos v0.1.0 plus 17 commits](https://github.com/team-hippodrome/diaulos/compare/v0.1.0...438fe68). The APK filename includes the upstream version and commit.
- **Recompa.** When Recompa opens Diaulos DS with a prepared ROM, the launcher takes it if no working one is set. A ROM you chose is never replaced by itself. The five language ROMs are optional files. The APK includes the Recompa manifest; the separate `recompa.json` is for catalogs.
- **Building.** To build it yourself, see [Building](docs/DIAULOS_DS.md#building).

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
