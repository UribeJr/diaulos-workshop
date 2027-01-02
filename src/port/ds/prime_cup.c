// The Prime Cup with four leagues (gDS.PrimeCup, docs/DIAULOS_DS.md): Poké, Great, Ultra and Master Ball, each with eight
// trainers of this app, in place of the game's single Prime Cup. Rules, stage and music stay the Prime Cup's.
// A league is the mode code 3 with the room 1-4, as the Poké Cup's balls are. Its battle-prep tables are built here as
// files DS_PRIME_FIRST_TABLE.. of ROM archive 0xB (the row's layout: glc_extra_trainers.c), so the screens, the team
// suggestion and the battle advice read them like the game's. The trainers' classes are the game's, and each borrows
// the text group of a trainer of that class: its picture and its lines, except for the greeting. Every move is one the
// Pokémon can learn in the game. What was won is kept beside the save (<save>.primecup) and never in it.
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "items.h"
#include "main_pool.h"
#include "moves.h"
#include "6AA80.h"

#include "ds/prime_cup.h"
#include "ds/tower.h"
#include "enhancements/enhancements.h"
#include "language_rom.h" // Port_GameTextString

#define MODE_PRIME 3
#define LEAGUES 4
#define TRAINERS 8
#define ROW_SIZE 0x98
#define MON_SIZE 24
#define TEXT_NAMES 42
#define TEXT_LINES 0x4C
#define GREETINGS 3            // the first lines of a trainer's text file
#define FIRST_NAME 120         // name ids (text file 42 entry + 1): the game has 106, Earl 200
#define AI_ROUND1 2            // COM AI profiles whose move weights are all neutral (glc_extra_trainers.c)
#define AI_ROUND2 175

typedef struct PrimeMon {
    u8 species, item, moves[4];
} PrimeMon;
typedef struct PrimeTrainer {
    u8 klass, group; // class id; the text group whose picture and lines the trainer has
    const char *greeting, *name; // translation/port.csv
    PrimeMon team[6];
} PrimeTrainer;

static const PrimeTrainer kTrainers[LEAGUES][TRAINERS] = {
    { // POKE
        { 34, 40, "PORT_PRIME_TIMO", "PORT_PRIME_NAME_TIMO",
          { { 15, SILVERPOWDER, { TWINEEDLE, SLUDGE_BOMB, SWORDS_DANCE, AGILITY } },
            { 12, BRIGHTPOWDER, { PSYBEAM, GUST, SLEEP_POWDER, GIGA_DRAIN } },
            { 166, GOLD_BERRY, { COMET_PUNCH, SWIFT, LIGHT_SCREEN, GIGA_DRAIN } },
            { 168, POISON_BARB, { SLUDGE_BOMB, GIGA_DRAIN, SPIDER_WEB, SCARY_FACE } },
            { 47, MIRACLE_SEED, { SPORE, GIGA_DRAIN, SLASH, SWORDS_DANCE } },
            { 193, QUICK_CLAW, { WING_ATTACK, SWIFT, DOUBLE_TEAM, SONICBOOM } } } },
        { 25, 75, "PORT_PRIME_PAULA", "PORT_PRIME_NAME_PAULA",
          { { 189, BRIGHTPOWDER, { GIGA_DRAIN, COTTON_SPORE, LEECH_SEED, HEADBUTT } },
            { 192, MIRACLE_SEED, { PETAL_DANCE, SUNNY_DAY, SYNTHESIS, GROWTH } },
            { 44, POISON_BARB, { SLUDGE_BOMB, GIGA_DRAIN, STUN_SPORE, MOONLIGHT } },
            { 70, QUICK_CLAW, { RAZOR_LEAF, SLEEP_POWDER, WRAP, ACID } },
            { 114, LEFTOVERS, { GIGA_DRAIN, BIND, STUN_SPORE, SLAM } },
            { 2, GOLD_BERRY, { RAZOR_LEAF, LEECH_SEED, BODY_SLAM, SYNTHESIS } } } },
        { 11, 72, "PORT_PRIME_MORITZ", "PORT_PRIME_NAME_MORITZ",
          { { 20, KINGS_ROCK, { HYPER_FANG, QUICK_ATTACK, SHADOW_BALL, DIG } },
            { 162, PINK_BOW, { SLAM, SHADOW_BALL, SURF, DEFENSE_CURL } },
            { 164, SHARP_BEAK, { WING_ATTACK, HYPNOSIS, DREAM_EATER, REFLECT } },
            { 28, SOFT_SAND, { EARTHQUAKE, SLASH, SAND_ATTACK, ROCK_SLIDE } },
            { 25, LIGHT_BALL, { THUNDERBOLT, QUICK_ATTACK, THUNDER_WAVE, IRON_TAIL } },
            { 33, GOLD_BERRY, { HORN_ATTACK, DOUBLE_KICK, THUNDERBOLT, BODY_SLAM } } } },
        { 18, 53, "PORT_PRIME_ROLF", "PORT_PRIME_NAME_ROLF",
          { { 36, PINK_BOW, { METRONOME, BODY_SLAM, MOONLIGHT, SING } },
            { 40, LEFTOVERS, { SING, BODY_SLAM, ROLLOUT, DEFENSE_CURL } },
            { 210, KINGS_ROCK, { BITE, HEADBUTT, SCARY_FACE, SHADOW_BALL } },
            { 176, BRIGHTPOWDER, { METRONOME, CHARM, FLY, DOUBLE_EDGE } },
            { 133, SCOPE_LENS, { BODY_SLAM, BITE, SHADOW_BALL, QUICK_ATTACK } },
            { 113, GOLD_BERRY, { SOFTBOILED, SING, EGG_BOMB, MINIMIZE } } } },
        { 14, 79, "PORT_PRIME_FERDI", "PORT_PRIME_NAME_FERDI",
          { { 101, MAGNET, { THUNDERBOLT, EXPLOSION, SWIFT, LIGHT_SCREEN } },
            { 110, POISON_BARB, { SLUDGE_BOMB, EXPLOSION, SMOKESCREEN, HAZE } },
            { 122, TWISTEDSPOON, { PSYCHIC_M, THUNDERBOLT, BARRIER, ENCORE } },
            { 102, QUICK_CLAW, { EGG_BOMB, LEECH_SEED, SLEEP_POWDER, EXPLOSION } },
            { 205, LEFTOVERS, { EXPLOSION, SPIKES, RAPID_SPIN, TAKE_DOWN } },
            { 137, KINGS_ROCK, { TRI_ATTACK, PSYBEAM, RECOVER, THUNDER_WAVE } } } },
        { 24, 83, "PORT_PRIME_NELE", "PORT_PRIME_NAME_NELE",
          { { 119, MYSTIC_WATER, { WATERFALL, HORN_DRILL, AGILITY, ICE_BEAM } },
            { 195, LEFTOVERS, { SURF, EARTHQUAKE, AMNESIA, REST } },
            { 222, HARD_STONE, { SURF, RECOVER, ANCIENTPOWER, TOXIC } },
            { 117, QUICK_CLAW, { SURF, ICE_BEAM, SMOKESCREEN, SWIFT } },
            { 171, MAGNET, { SURF, THUNDERBOLT, CONFUSE_RAY, RAIN_DANCE } },
            { 184, PINK_BOW, { SURF, ROLLOUT, DEFENSE_CURL, RAIN_DANCE } } } },
        { 22, 114, "PORT_PRIME_HOLGER", "PORT_PRIME_NAME_HOLGER",
          { { 18, SHARP_BEAK, { WING_ATTACK, QUICK_ATTACK, SAND_ATTACK, STEEL_WING } },
            { 22, KINGS_ROCK, { DRILL_PECK, PURSUIT, AGILITY, DOUBLE_EDGE } },
            { 85, QUICK_CLAW, { TRI_ATTACK, DRILL_PECK, AGILITY, STEEL_WING } },
            { 83, STICK, { SLASH, SWORDS_DANCE, FLY, SAND_ATTACK } },
            { 42, LEFTOVERS, { WING_ATTACK, CONFUSE_RAY, BITE, GIGA_DRAIN } },
            { 178, TWISTEDSPOON, { PSYCHIC_M, CONFUSE_RAY, FLY, NIGHT_SHADE } } } },
        { 3, 115, "PORT_PRIME_JULIA", "PORT_PRIME_NAME_JULIA",
          { { 26, MAGNET, { THUNDERBOLT, BODY_SLAM, THUNDER_WAVE, AGILITY } },
            { 38, CHARCOAL, { FLAMETHROWER, CONFUSE_RAY, QUICK_ATTACK, FAINT_ATTACK } },
            { 203, TWISTEDSPOON, { PSYCHIC_M, STOMP, CRUNCH, AGILITY } },
            { 217, LEFTOVERS, { SLASH, EARTHQUAKE, FAINT_ATTACK, ROAR } },
            { 45, MIRACLE_SEED, { GIGA_DRAIN, SLUDGE_BOMB, SLEEP_POWDER, MOONLIGHT } },
            { 128, KINGS_ROCK, { BODY_SLAM, EARTHQUAKE, PURSUIT, SCARY_FACE } } } },
    },
    { // GREAT
        { 35, 42, "PORT_PRIME_GEORG", "PORT_PRIME_NAME_GEORG",
          { { 76, HARD_STONE, { EARTHQUAKE, ROCK_SLIDE, EXPLOSION, ROLLOUT } },
            { 95, QUICK_CLAW, { ROCK_SLIDE, EARTHQUAKE, SANDSTORM, EXPLOSION } },
            { 28, BRIGHTPOWDER, { EARTHQUAKE, SLASH, SWORDS_DANCE, ROCK_SLIDE } },
            { 232, SOFT_SAND, { EARTHQUAKE, RAPID_SPIN, BODY_SLAM, ROLLOUT } },
            { 213, LEFTOVERS, { TOXIC, WRAP, REST, SANDSTORM } },
            { 112, GOLD_BERRY, { EARTHQUAKE, HORN_DRILL, ROCK_SLIDE, BODY_SLAM } } } },
        { 26, 50, "PORT_PRIME_INGO", "PORT_PRIME_NAME_INGO",
          { { 126, CHARCOAL, { FIRE_BLAST, THUNDERPUNCH, CONFUSE_RAY, SUNNY_DAY } },
            { 78, KINGS_ROCK, { FIRE_BLAST, STOMP, AGILITY, FIRE_SPIN } },
            { 219, HARD_STONE, { FLAMETHROWER, ROCK_SLIDE, AMNESIA, REST } },
            { 59, LEFTOVERS, { FLAMETHROWER, EXTREMESPEED, CRUNCH, SUNNY_DAY } },
            { 229, BLACKGLASSES, { FLAMETHROWER, CRUNCH, SUNNY_DAY, SOLARBEAM } },
            { 38, BRIGHTPOWDER, { FIRE_BLAST, CONFUSE_RAY, HYPNOSIS, FAINT_ATTACK } } } },
        { 16, 118, "PORT_PRIME_LENI", "PORT_PRIME_NAME_LENI",
          { { 124, NEVERMELTICE, { ICE_BEAM, PSYCHIC_M, LOVELY_KISS, BODY_SLAM } },
            { 87, LEFTOVERS, { SURF, ICE_BEAM, REST, BODY_SLAM } },
            { 221, SOFT_SAND, { EARTHQUAKE, ICE_BEAM, ROCK_SLIDE, AMNESIA } },
            { 91, QUICK_CLAW, { ICE_BEAM, SURF, SPIKES, EXPLOSION } },
            { 215, SCOPE_LENS, { SLASH, ICE_BEAM, FAINT_ATTACK, SCREECH } },
            { 225, SHARP_BEAK, { FLY, ICE_BEAM, QUICK_ATTACK, THIEF } } } },
        { 21, 116, "PORT_PRIME_HINNERK", "PORT_PRIME_NAME_HINNERK",
          { { 130, KINGS_ROCK, { HYDRO_PUMP, BITE, BODY_SLAM, RAIN_DANCE } },
            { 224, MYSTIC_WATER, { SURF, ICE_BEAM, FLAMETHROWER, OCTAZOOKA } },
            { 73, POISON_BARB, { SURF, SLUDGE_BOMB, WRAP, BARRIER } },
            { 99, SCOPE_LENS, { CRABHAMMER, SWORDS_DANCE, BODY_SLAM, GUILLOTINE } },
            { 226, LEFTOVERS, { SURF, WING_ATTACK, CONFUSE_RAY, HAZE } },
            { 211, QUICK_CLAW, { SLUDGE_BOMB, SURF, SPIKES, MINIMIZE } } } },
        { 30, 51, "PORT_PRIME_RONNY", "PORT_PRIME_NAME_RONNY",
          { { 89, POISON_BARB, { SLUDGE_BOMB, FIRE_BLAST, MINIMIZE, EXPLOSION } },
            { 110, QUICK_CLAW, { SLUDGE_BOMB, THUNDERBOLT, EXPLOSION, SMOKESCREEN } },
            { 24, KINGS_ROCK, { SLUDGE_BOMB, EARTHQUAKE, GLARE, CRUNCH } },
            { 169, BRIGHTPOWDER, { WING_ATTACK, CONFUSE_RAY, GIGA_DRAIN, BITE } },
            { 34, SOFT_SAND, { EARTHQUAKE, BODY_SLAM, THUNDERBOLT, ICE_BEAM } },
            { 49, LEFTOVERS, { PSYCHIC_M, SLUDGE_BOMB, SLEEP_POWDER, GIGA_DRAIN } } } },
        { 12, 47, "PORT_PRIME_KORBINIAN", "PORT_PRIME_NAME_KORBINIAN",
          { { 97, LEFTOVERS, { PSYCHIC_M, HYPNOSIS, DREAM_EATER, HEADBUTT } },
            { 65, TWISTEDSPOON, { PSYCHIC_M, FIRE_PUNCH, RECOVER, REFLECT } },
            { 122, BRIGHTPOWDER, { PSYCHIC_M, THUNDERBOLT, BARRIER, LIGHT_SCREEN } },
            { 80, KINGS_ROCK, { SURF, PSYCHIC_M, AMNESIA, REST } },
            { 178, SHARP_BEAK, { PSYCHIC_M, DRILL_PECK, CONFUSE_RAY, GIGA_DRAIN } },
            { 203, PINK_BOW, { PSYCHIC_M, CRUNCH, STOMP, EARTHQUAKE } } } },
        { 32, 85, "PORT_PRIME_YUKI", "PORT_PRIME_NAME_YUKI",
          { { 134, MYSTIC_WATER, { SURF, ICE_BEAM, ACID_ARMOR, BITE } },
            { 135, MAGNET, { THUNDERBOLT, PIN_MISSILE, THUNDER_WAVE, DOUBLE_KICK } },
            { 136, CHARCOAL, { FLAMETHROWER, BODY_SLAM, SMOG, QUICK_ATTACK } },
            { 196, TWISTEDSPOON, { PSYCHIC_M, MORNING_SUN, SWIFT, SAND_ATTACK } },
            { 197, BLACKGLASSES, { FAINT_ATTACK, CONFUSE_RAY, MOONLIGHT, TOXIC } },
            { 133, SCOPE_LENS, { BODY_SLAM, SHADOW_BALL, SAND_ATTACK, BATON_PASS } } } },
        { 13, 87, "PORT_PRIME_ALBERT", "PORT_PRIME_NAME_ALBERT",
          { { 53, PINK_BOW, { SLASH, SHADOW_BALL, HYPNOSIS, SCREECH } },
            { 115, KINGS_ROCK, { BODY_SLAM, EARTHQUAKE, ROCK_SLIDE, DIZZY_PUNCH } },
            { 241, LEFTOVERS, { BODY_SLAM, MILK_DRINK, CURSE, EARTHQUAKE } },
            { 181, MAGNET, { THUNDERBOLT, FIRE_PUNCH, THUNDER_WAVE, BODY_SLAM } },
            { 59, CHARCOAL, { FLAMETHROWER, EXTREMESPEED, CRUNCH, IRON_TAIL } },
            { 233, BRIGHTPOWDER, { TRI_ATTACK, ICE_BEAM, RECOVER, THUNDERBOLT } } } },
    },
    { // ULTRA
        { 9, 113, "PORT_PRIME_BOLKO", "PORT_PRIME_NAME_BOLKO",
          { { 68, BLACKBELT, { CROSS_CHOP, EARTHQUAKE, ROCK_SLIDE, BODY_SLAM } },
            { 106, KINGS_ROCK, { HI_JUMP_KICK, BODY_SLAM, MEDITATE, MACH_PUNCH } },
            { 107, GOLD_BERRY, { SUBMISSION, BODY_SLAM, ICE_PUNCH, AGILITY } },
            { 237, LEFTOVERS, { HI_JUMP_KICK, HEADBUTT, RAPID_SPIN, CURSE } },
            { 62, MYSTIC_WATER, { SURF, SUBMISSION, HYPNOSIS, ICE_BEAM } },
            { 214, SILVERPOWDER, { MEGAHORN, REVERSAL, EARTHQUAKE, ENDURE } } } },
        { 23, 117, "PORT_PRIME_EMIL", "PORT_PRIME_NAME_EMIL",
          { { 233, LEFTOVERS, { TRI_ATTACK, ICE_BEAM, RECOVER, THUNDERBOLT } },
            { 82, MAGNET, { THUNDERBOLT, TRI_ATTACK, THUNDER_WAVE, REFLECT } },
            { 142, KINGS_ROCK, { ANCIENTPOWER, EARTHQUAKE, FIRE_BLAST, WING_ATTACK } },
            { 139, MYSTIC_WATER, { SURF, ICE_BEAM, ANCIENTPOWER, REST } },
            { 141, SCOPE_LENS, { SLASH, SURF, SWORDS_DANCE, ANCIENTPOWER } },
            { 110, QUICK_CLAW, { SLUDGE_BOMB, FIRE_BLAST, THUNDERBOLT, EXPLOSION } } } },
        { 29, 54, "PORT_PRIME_ANSELM", "PORT_PRIME_NAME_ANSELM",
          { { 3, MIRACLE_SEED, { RAZOR_LEAF, SLEEP_POWDER, LEECH_SEED, BODY_SLAM } },
            { 103, KINGS_ROCK, { PSYCHIC_M, GIGA_DRAIN, SLEEP_POWDER, EXPLOSION } },
            { 154, BRIGHTPOWDER, { RAZOR_LEAF, BODY_SLAM, REFLECT, SYNTHESIS } },
            { 196, TWISTEDSPOON, { PSYCHIC_M, MORNING_SUN, REFLECT, BITE } },
            { 213, GOLD_BERRY, { TOXIC, ENCORE, REST, WRAP } },
            { 242, LEFTOVERS, { SOFTBOILED, TOXIC, ICE_BEAM, THUNDERBOLT } } } },
        { 1, 73, "PORT_PRIME_WALBURGA", "PORT_PRIME_NAME_WALBURGA",
          { { 94, SPELL_TAG, { THUNDERBOLT, PSYCHIC_M, HYPNOSIS, DREAM_EATER } },
            { 200, BRIGHTPOWDER, { SHADOW_BALL, CONFUSE_RAY, PSYCHIC_M, PERISH_SONG } },
            { 197, LEFTOVERS, { FAINT_ATTACK, CONFUSE_RAY, MOONLIGHT, MEAN_LOOK } },
            { 229, BLACKGLASSES, { FLAMETHROWER, CRUNCH, SLUDGE_BOMB, COUNTER } },
            { 199, KINGS_ROCK, { SURF, PSYCHIC_M, AMNESIA, THUNDER_WAVE } },
            { 97, TWISTEDSPOON, { PSYCHIC_M, HYPNOSIS, NIGHTMARE, THUNDERPUNCH } } } },
        { 6, 55, "PORT_PRIME_KUNO", "PORT_PRIME_NAME_KUNO",
          { { 34, SOFT_SAND, { EARTHQUAKE, ICE_BEAM, THUNDERBOLT, FIRE_BLAST } },
            { 31, POISON_BARB, { EARTHQUAKE, THUNDERBOLT, ICE_BEAM, FIRE_BLAST } },
            { 6, CHARCOAL, { FIRE_BLAST, EARTHQUAKE, WING_ATTACK, SWORDS_DANCE } },
            { 160, MYSTIC_WATER, { SURF, EARTHQUAKE, CRUNCH, ICE_BEAM } },
            { 112, QUICK_CLAW, { EARTHQUAKE, ROCK_SLIDE, HORN_DRILL, BODY_SLAM } },
            { 248, LEFTOVERS, { ROCK_SLIDE, CRUNCH, EARTHQUAKE, FIRE_BLAST } } } },
        { 10, 76, "PORT_PRIME_LENNY", "PORT_PRIME_NAME_LENNY",
          { { 125, KINGS_ROCK, { THUNDERBOLT, ICE_PUNCH, CROSS_CHOP, PSYCHIC_M } },
            { 181, LEFTOVERS, { THUNDERBOLT, FIRE_PUNCH, THUNDER_WAVE, DYNAMICPUNCH } },
            { 135, MAGNET, { THUNDERBOLT, THUNDER_WAVE, SHADOW_BALL, DOUBLE_KICK } },
            { 26, BRIGHTPOWDER, { THUNDERBOLT, SURF, BODY_SLAM, THUNDER_WAVE } },
            { 82, METAL_COAT, { THUNDERBOLT, TRI_ATTACK, THUNDER_WAVE, REFLECT } },
            { 171, MYSTIC_WATER, { SURF, THUNDERBOLT, ICE_BEAM, CONFUSE_RAY } } } },
        { 28, 77, "PORT_PRIME_FIETE", "PORT_PRIME_NAME_FIETE",
          { { 130, QUICK_CLAW, { HYDRO_PUMP, THUNDER, BODY_SLAM, RAIN_DANCE } },
            { 121, BRIGHTPOWDER, { SURF, THUNDERBOLT, PSYCHIC_M, RECOVER } },
            { 131, NEVERMELTICE, { SURF, ICE_BEAM, THUNDERBOLT, SING } },
            { 9, LEFTOVERS, { SURF, ICE_BEAM, EARTHQUAKE, REST } },
            { 230, DRAGON_FANG, { SURF, DRAGONBREATH, ICE_BEAM, RAIN_DANCE } },
            { 160, MYSTIC_WATER, { SURF, CRUNCH, ROCK_SLIDE, EARTHQUAKE } } } },
        { 2, 119, "PORT_PRIME_VIKTOR", "PORT_PRIME_NAME_VIKTOR",
          { { 128, PINK_BOW, { BODY_SLAM, EARTHQUAKE, IRON_TAIL, PURSUIT } },
            { 121, MYSTIC_WATER, { SURF, THUNDERBOLT, PSYCHIC_M, RECOVER } },
            { 65, TWISTEDSPOON, { PSYCHIC_M, THUNDERPUNCH, FIRE_PUNCH, RECOVER } },
            { 212, METAL_COAT, { STEEL_WING, SWORDS_DANCE, SLASH, WING_ATTACK } },
            { 157, CHARCOAL, { FLAMETHROWER, THUNDERPUNCH, EARTHQUAKE, QUICK_ATTACK } },
            { 143, LEFTOVERS, { BODY_SLAM, EARTHQUAKE, CURSE, REST } } } },
    },
    { // MASTER
        { 8, 45, "PORT_PRIME_SILAS", "PORT_PRIME_NAME_SILAS",
          { { 94, SPELL_TAG, { THUNDERBOLT, ICE_PUNCH, HYPNOSIS, DESTINY_BOND } },
            { 229, BLACKGLASSES, { FLAMETHROWER, CRUNCH, SLUDGE_BOMB, SOLARBEAM } },
            { 53, SCOPE_LENS, { SLASH, HYPNOSIS, SHADOW_BALL, THUNDERBOLT } },
            { 169, BRIGHTPOWDER, { WING_ATTACK, CONFUSE_RAY, GIGA_DRAIN, TOXIC } },
            { 215, QUICK_CLAW, { SLASH, ICE_BEAM, SHADOW_BALL, SCREECH } },
            { 197, LEFTOVERS, { FAINT_ATTACK, CONFUSE_RAY, MOONLIGHT, TOXIC } } } },
        { 17, 110, "PORT_PRIME_HELENE", "PORT_PRIME_NAME_HELENE",
          { { 242, LEFTOVERS, { SOFTBOILED, ICE_BEAM, THUNDERBOLT, TOXIC } },
            { 227, SHARP_BEAK, { DRILL_PECK, STEEL_WING, WHIRLWIND, CURSE } },
            { 65, TWISTEDSPOON, { PSYCHIC_M, THUNDERPUNCH, ICE_PUNCH, RECOVER } },
            { 134, MYSTIC_WATER, { SURF, ICE_BEAM, ACID_ARMOR, REST } },
            { 205, QUICK_CLAW, { EXPLOSION, SPIKES, TOXIC, DOUBLE_EDGE } },
            { 233, KINGS_ROCK, { TRI_ATTACK, ICE_BEAM, THUNDERBOLT, RECOVER } } } },
        { 44, 18, "PORT_PRIME_VERA", "PORT_PRIME_NAME_VERA",
          { { 89, POISON_BARB, { SLUDGE_BOMB, FIRE_BLAST, THUNDERBOLT, EXPLOSION } },
            { 73, BRIGHTPOWDER, { SURF, SLUDGE_BOMB, ICE_BEAM, SWORDS_DANCE } },
            { 130, KINGS_ROCK, { SURF, THUNDERBOLT, BODY_SLAM, ICE_BEAM } },
            { 229, BLACKGLASSES, { FIRE_BLAST, CRUNCH, SLUDGE_BOMB, SUNNY_DAY } },
            { 31, SOFT_SAND, { EARTHQUAKE, ICE_BEAM, THUNDERBOLT, BODY_SLAM } },
            { 248, LEFTOVERS, { ROCK_SLIDE, CRUNCH, EARTHQUAKE, FIRE_BLAST } } } },
        { 27, 80, "PORT_PRIME_MIA", "PORT_PRIME_NAME_MIA",
          { { 34, SOFT_SAND, { EARTHQUAKE, ICE_BEAM, THUNDERBOLT, FIRE_BLAST } },
            { 31, POISON_BARB, { EARTHQUAKE, ICE_BEAM, THUNDERBOLT, FIRE_BLAST } },
            { 128, KINGS_ROCK, { BODY_SLAM, EARTHQUAKE, IRON_TAIL, PURSUIT } },
            { 241, LEFTOVERS, { BODY_SLAM, EARTHQUAKE, CURSE, MILK_DRINK } },
            { 62, MYSTIC_WATER, { SURF, ICE_BEAM, EARTHQUAKE, HYPNOSIS } },
            { 186, GOLD_BERRY, { SURF, ICE_BEAM, PERISH_SONG, HYPNOSIS } } } },
        { 7, 41, "PORT_PRIME_LARS", "PORT_PRIME_NAME_LARS",
          { { 230, DRAGON_FANG, { HYDRO_PUMP, RAIN_DANCE, ICE_BEAM, DRAGONBREATH } },
            { 121, MAGNET, { SURF, THUNDER, PSYCHIC_M, RECOVER } },
            { 131, NEVERMELTICE, { SURF, ICE_BEAM, THUNDER, RAIN_DANCE } },
            { 160, MYSTIC_WATER, { SURF, CRUNCH, EARTHQUAKE, ROCK_SLIDE } },
            { 134, LEFTOVERS, { SURF, ICE_BEAM, ACID_ARMOR, REST } },
            { 91, QUICK_CLAW, { SURF, ICE_BEAM, SPIKES, EXPLOSION } } } },
        { 3, 115, "PORT_PRIME_DRAKA", "PORT_PRIME_NAME_DRAKA",
          { { 149, LEFTOVERS, { OUTRAGE, EXTREMESPEED, THUNDERBOLT, ICE_BEAM } },
            { 230, DRAGON_FANG, { SURF, ICE_BEAM, DRAGONBREATH, REST } },
            { 130, MYSTIC_WATER, { SURF, THUNDERBOLT, BODY_SLAM, ICE_BEAM } },
            { 142, KINGS_ROCK, { ANCIENTPOWER, EARTHQUAKE, FIRE_BLAST, WING_ATTACK } },
            { 6, CHARCOAL, { FIRE_BLAST, EARTHQUAKE, WING_ATTACK, SWORDS_DANCE } },
            { 248, HARD_STONE, { ROCK_SLIDE, CRUNCH, EARTHQUAKE, FIRE_BLAST } } } },
        { 4, 44, "PORT_PRIME_ROXANA", "PORT_PRIME_NAME_ROXANA",
          { { 124, NEVERMELTICE, { ICE_BEAM, PSYCHIC_M, LOVELY_KISS, BODY_SLAM } },
            { 196, TWISTEDSPOON, { PSYCHIC_M, BITE, MORNING_SUN, REFLECT } },
            { 121, MYSTIC_WATER, { SURF, THUNDERBOLT, PSYCHIC_M, RECOVER } },
            { 59, CHARCOAL, { FLAMETHROWER, EXTREMESPEED, CRUNCH, IRON_TAIL } },
            { 154, LEFTOVERS, { RAZOR_LEAF, EARTHQUAKE, BODY_SLAM, SYNTHESIS } },
            { 78, KINGS_ROCK, { FIRE_BLAST, BODY_SLAM, HYPNOSIS, IRON_TAIL } } } },
        { 42, 0, "PORT_PRIME_EXUS", "PORT_PRIME_NAME_EXUS",
          { { 143, LEFTOVERS, { BODY_SLAM, EARTHQUAKE, CURSE, REST } },
            { 145, MAGNET, { THUNDERBOLT, DRILL_PECK, THUNDER_WAVE, LIGHT_SCREEN } },
            { 245, MYSTIC_WATER, { SURF, ICE_BEAM, MIRROR_COAT, REST } },
            { 244, CHARCOAL, { FIRE_BLAST, STOMP, SUNNY_DAY, SOLARBEAM } },
            { 149, KINGS_ROCK, { OUTRAGE, EXTREMESPEED, ICE_BEAM, THUNDER_WAVE } },
            { 248, QUICK_CLAW, { ROCK_SLIDE, CRUNCH, EARTHQUAKE, PURSUIT } } } },
    },
};

// In the second round the last trainer of the Master Ball brings these for the Pokémon at kLegendPlaces
static const PrimeMon kLegends[3] = {
    { 150, TWISTEDSPOON, { PSYCHIC_M, ICE_BEAM, THUNDERBOLT, RECOVER } },
    { 249, SHARP_BEAK, { AEROBLAST, PSYCHIC_M, RECOVER, WHIRLWIND } },
    { 250, CHARCOAL, { SACRED_FIRE, EARTHQUAKE, THUNDERBOLT, RECOVER } }
};
static const s8 kLegendPlaces[6] = { -1, 0, 1, 2, -1, -1 }; // the legend that takes each place, -1 none

// Stat Exp. of each stat and the DV, by league and round
static const struct {
    u16 statExp;
    u8 dv;
} kStrength[LEAGUES][2] = {
    { { 8000, 5 }, { 25600, 9 } },
    { { 8000, 5 }, { 25600, 9 } },
    { { 12000, 6 }, { 27000, 9 } },
    { { 9000, 6 }, { 30000, 10 } },
};

s32 DiaulosDsPrimeLeague(u16 code, s32 room) {
    return code == MODE_PRIME && room >= 1 && room <= LEAGUES ? room : 0;
}

s32 DiaulosDsPrimeTableId(u16 code, s32 room, s32 round2) {
    const s32 league = DiaulosDsPrimeLeague(code, room);
    return league != 0 ? DS_PRIME_FIRST_TABLE + (league - 1) * 2 + (round2 != 0) : -1;
}

static void Put16(u8* p, s32 value) {
    p[0] = value >> 8;
    p[1] = value & 0xFF;
}

u8* DiaulosDsPrimeTable(s32 file) {
    const s32 league = (file - DS_PRIME_FIRST_TABLE) / 2, round2 = (file - DS_PRIME_FIRST_TABLE) & 1;
    s32 i, j, k, dvs;
    u8* table;
    if (file < DS_PRIME_FIRST_TABLE || file >= DS_PRIME_FIRST_TABLE + DS_PRIME_TABLES) return NULL;
    table = main_pool_alloc(4 + (TRAINERS + 1) * ROW_SIZE, 0);
    if (table == NULL) return NULL;
    memset(table, 0, 4 + TRAINERS * ROW_SIZE);
    memset(table + 4 + TRAINERS * ROW_SIZE, 0xFF, ROW_SIZE);
    table[0] = TRAINERS;
    dvs = kStrength[league][round2].dv * 0x1111;
    if (dvs == 0xAAAA) dvs ^= 1; // (all ten would be a shiny Pokémon)
    for (i = 0; i < TRAINERS; i++) {
        const PrimeTrainer* trainer = &kTrainers[league][i];
        u8* row = table + 4 + i * ROW_SIZE;
        row[0] = trainer->klass;
        row[1] = FIRST_NAME + league * TRAINERS + i;
        row[2] = round2 ? AI_ROUND2 : AI_ROUND1;
        row[3] = trainer->group;
        row[4] = 6;
        for (j = 0; j < 6; j++) {
            const PrimeMon* from = &trainer->team[j];
            u8* mon = row + 8 + j * MON_SIZE;
            if (round2 && league == LEAGUES - 1 && i == TRAINERS - 1 && kLegendPlaces[j] >= 0) {
                from = &kLegends[kLegendPlaces[j]];
            }
            mon[0] = 100;
            mon[1] = from->species;
            mon[2] = from->item;
            memcpy(mon + 4, from->moves, 4);
            mon[9] = 128; // happiness
            for (k = 0; k < 5; k++) Put16(mon + 10 + k * 2, kStrength[league][round2].statExp);
            Put16(mon + 20, dvs);
        }
    }
    return table;
}

// Native castle rows supply the actual boss identity, portrait and signature team from the player's ROM.
extern void* BinArchive_GetFile(void* archive, s32 file_number);
extern s32 Port_MoveIsLegal(s32 species, s32 move, s32 level);
extern u8 Move_GetPower(u8 move);
static void TowerScaleMon(u8* mon, int level, int tier, int boss) {
    int used = 0, damaging = 0;
    u8 moves[4] = {0};
    mon[0] = level;
    for (int i = 0; i < 4; ++i) {
        int move = mon[4+i];
        if (move && Port_MoveIsLegal(mon[1], move, level)) {
            int duplicate = 0;
            for (int j = 0; j < used; ++j) if (moves[j] == move) duplicate = 1;
            if (!duplicate) { moves[used++] = move; damaging |= Move_GetPower(move) > 0; }
        }
    }
    if (!damaging) for (int move = 1; move <= 251; ++move) {
        if (Move_GetPower(move) >= 35 && Port_MoveIsLegal(mon[1], move, level)) {
            if (used < 4) moves[used++] = move; else moves[3] = move;
            damaging = 1;
            break;
        }
    }
    // Extremely low-level evolutions may lack a usable move. Use a valid early-game species instead.
    if (!damaging) { mon[1] = 25; mon[2] = 0; memset(moves, 0, sizeof(moves)); moves[0] = THUNDERSHOCK; }
    memcpy(mon + 4, moves, 4);
    if (!boss && tier == 0) mon[2] = 0;
    mon[9] = 70 + tier * 30;
    for (int k = 0; k < 5; ++k) Put16(mon + 10 + k * 2, (tier + boss) * 6000);
    int dv = 6 + tier + boss;
    Put16(mon + 20, dv * 0x1111);
}
uint8_t* DiaulosDsTowerTable(void* archive) {
    static const int nodes[10] = {1,2,3,4,5,6,8,9,11,20};
    static const int rows[10] = {1,2,2,2,1,0,2,2,0,0};
    // Build a stable roster once per native cup, not on every companion/preview load.
    static unsigned cacheGeneration;
    static u8 cached[4 + (TRAINERS + 1) * ROW_SIZE];
    const unsigned generation = DiaulosDsTowerGeneration();
    if (generation != cacheGeneration) {
    u8* table = cached;
    memset(table, 0, 4 + TRAINERS * ROW_SIZE);
    memset(table + 4 + TRAINERS * ROW_SIZE, 0xFF, ROW_SIZE);
    table[0] = TRAINERS;
    for (int i = 0; i < TRAINERS; ++i) {
        int floor = DiaulosDsTowerBlockStart() + i + 1;
        int tier = DsTowerTier(floor), boss = DsTowerBoss(floor);
        int trainerIndex = (int)((DiaulosDsTowerSeed() + (unsigned)floor * 3u) % TRAINERS);
        const PrimeTrainer* trainer = &kTrainers[tier][trainerIndex];
        u8* row = table + 4 + i * ROW_SIZE;
        row[0] = trainer->klass; row[1] = FIRST_NAME + tier * TRAINERS + trainerIndex;
        row[2] = tier >= 2 ? AI_ROUND2 : AI_ROUND1; row[3] = trainer->group; row[4] = 6;
        for (int j = 0; j < 6; ++j) {
            u8* mon = row + 8 + j * MON_SIZE;
            mon[1] = trainer->team[j].species; mon[2] = trainer->team[j].item;
            memcpy(mon + 4, trainer->team[j].moves, 4);
        }
        if (boss >= 0) {
            const u8* native = BinArchive_GetFile(archive, 12 + nodes[boss] + (tier >= 2 ? 27 : 0));
            if (native && rows[boss] < native[0]) memcpy(row, native + 4 + rows[boss] * ROW_SIZE, ROW_SIZE);
        }
        if (row[4] > 6) row[4] = 6;
        for (int j = 0; j < row[4]; ++j) TowerScaleMon(row + 8 + j * MON_SIZE, DiaulosDsTowerLevel(), tier, boss >= 0);
    }
    cacheGeneration = generation;
    }
    u8* table = main_pool_alloc(sizeof cached, 0);
    if (table) memcpy(table, cached, sizeof cached);
    return table;
}

// ---- text ----

extern void* Text_LookupString(void* destination, s32 capacity, s32 archiveId, s32 entryId);

const char* DiaulosDsPrimeText(s32 file, s32 entry) {
    static char greeting[GREETINGS][256]; // (the screen keeps the pointer)
    static s32 reading;
    const char *own, *end;
    s32 league, i;
    if (file == DS_TOWER_TEXT_ARCHIVE && DiaulosDsTowerPending()) {
        static const char* caps[] = {"PORT_TOWER_CAP25","PORT_TOWER_CAP50","PORT_TOWER_CAP75","PORT_TOWER_CAP100"};
        if (entry == 0) return Port_GameTextString("PORT_TOWER_NAME");
        if (entry == 1) return Port_GameTextString("PORT_TOWER_DESC");
        if (entry == 2) return Port_GameTextString(caps[DiaulosDsTowerPending()/25-1]);
    }
    if (file == TEXT_NAMES) {
        i = entry + 1 - FIRST_NAME;
        return i >= 0 && i < LEAGUES * TRAINERS ? Port_GameTextString(kTrainers[i / TRAINERS][i % TRAINERS].name) : NULL;
    }
    if (DiaulosDsTowerActive()) return NULL; // preserve native boss greetings
    if (reading || file < TEXT_LINES || file > TEXT_LINES + 0xFF || entry < 0 || entry >= GREETINGS) return NULL;
    league = DiaulosDsPrimeLeague(BattleSetup_GetModeCode(), BattleSetup_GetRoom());
    if (league == 0) return NULL;
    for (i = 0; i < TRAINERS; i++) {
        if (kTrainers[league - 1][i].group == file - TEXT_LINES) break;
    }
    if (i == TRAINERS) return NULL;
    // The game's own line begins with the tag that names the picture
    reading = 1;
    own = Text_LookupString(NULL, 0, file, entry);
    reading = 0;
    end = own != NULL && own[0] == '<' ? strchr(own, '>') : NULL;
    if (end == NULL || end - own > 32) return NULL;
    snprintf(greeting[entry], sizeof(greeting[entry]), "%.*s%s", (int)(end + 1 - own), own,
             Port_GameTextString(kTrainers[league - 1][i].greeting));
    return greeting[entry];
}

// ---- the leagues won, for each save file ----

static char sPath[1024];
static s32 sCleared[2];

static void Load(void) {
    char path[sizeof(sPath)];
    FILE* f;
    s32 round1 = 0, round2 = 0;
    snprintf(path, sizeof(path), "%s.primecup", Port_FlashFilePath());
    if (strcmp(path, sPath) == 0) return;
    strcpy(sPath, path);
    f = fopen(path, "r");
    if (f != NULL) {
        int a = 0, b = 0;
        if (fscanf(f, "round1 %i round2 %i", &a, &b) == 2) round1 = a, round2 = b;
        fclose(f);
    }
    sCleared[0] = round1 & 0xF;
    sCleared[1] = round2 & 0xF;
}

s32 DiaulosDsPrimeCleared(s32 round2) {
    Load();
    return sCleared[round2 != 0];
}

void DiaulosDsPrimeWon(s32 league, s32 round2) {
    FILE* f;
    if (league < 1 || league > LEAGUES) return;
    Load();
    sCleared[round2 != 0] |= 1 << (league - 1);
    f = fopen(sPath, "w");
    if (f == NULL) {
        fprintf(stderr, "[ds] could not write %s\n", sPath);
        return;
    }
    fprintf(f, "round1 %d\nround2 %d\n", (int)sCleared[0], (int)sCleared[1]);
    fclose(f);
}
