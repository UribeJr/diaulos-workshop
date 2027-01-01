package io.github.exusxt.diaulosds;

// A battle calculation for the suggestions, independent of Android: single Pokémon or teams fight each other many times
// with their real stats, moves, types and items, and both sides choose sensible moves. For whole teams it leaves out what
// hardly ever decides a battle (PP, weather, Substitute, trapping, stealing, copied moves), so it is an estimate.
// A battle that goes on from a Position (the advice during a battle) has most of that: see "live" below.
final class Duel implements BattleAdvice.Battle {
    static final class Fighter {
        int species, level, type1, type2, item;
        int[] stats = new int[6]; // HP, Attack, Defense, Speed, Special Attack, Special Defense
        int[][] moves = {};       // rows of the move table
    }

    // The columns of a move (DsTeamMove in panel.h). POWER: -1 the user's level, below that fixed damage
    static final int TYPE = 0, POWER = 1, ACCURACY = 2, PHYSICAL = 3, EFFECT = 4, CHANCE = 5, NUMBER = 6, COLUMNS = 7;

    // The game's effect numbers
    private static final int SLEEP = 0x01, POISON_HIT = 0x02, DRAIN = 0x03, BURN_HIT = 0x04, FREEZE_HIT = 0x05,
        PARALYZE_HIT = 0x06, EXPLODE = 0x07, DREAM_EATER = 0x08, ATTACK_UP = 0x0A, EVASION_UP = 0x10, NEVER_MISSES = 0x11,
        ATTACK_DOWN = 0x12, EVASION_DOWN = 0x18, RAMPAGE = 0x1B, MULTI_HIT = 0x1D, FLINCH_HIT = 0x1F, HEAL = 0x20, TOXIC = 0x21,
        LIGHT_SCREEN = 0x23, TRI_ATTACK = 0x24, KNOCK_OUT = 0x26, RAZOR_WIND = 0x27, HALF_HP = 0x28, TWO_HITS = 0x2C,
        JUMP_KICK = 0x2D, RECOIL = 0x30, CONFUSE = 0x31, ATTACK_UP2 = 0x32, EVASION_UP2 = 0x38, ATTACK_DOWN2 = 0x3A,
        EVASION_DOWN2 = 0x40, REFLECT = 0x41, POISON = 0x42, PARALYZE = 0x43, ATTACK_DOWN_HIT = 0x44, ACCURACY_DOWN_HIT = 0x49,
        SKY_ATTACK = 0x4B, CONFUSE_HIT = 0x4C, TWINEEDLE = 0x4D, RECHARGE = 0x50, LEECH_SEED = 0x54, PSYWAVE = 0x58,
        COUNTER = 0x59, SNORE = 0x5C, DESTINY_BOND = 0x62, REVERSAL = 0x63, FIRST = 0x67, TRIPLE_KICK = 0x68, FLAME_WHEEL = 0x6C,
        CURSE = 0x6D, ROLLOUT = 0x75, SWAGGER = 0x76, PRESENT = 0x7A, SACRED_FIRE = 0x7D, MAGNITUDE = 0x7E, SUN_HEAL = 0x84,
        MOON_HEAL = 0x86, DEFENSE_UP_HIT = 0x8A, ATTACK_UP_HIT = 0x8B, ALL_UP_HIT = 0x8C, BELLY_DRUM = 0x8E, MIRROR_COAT = 0x90,
        SKULL_BASH = 0x91, TWISTER = 0x92, STOMP = 0x96, SOLAR_BEAM = 0x97, THUNDER = 0x98, FLY = 0x9B;
    // Only in a live battle
    private static final int HAZE = 0x19, ROAR = 0x1C, TRAP = 0x2A, FOCUS_ENERGY = 0x2F, SUBSTITUTE = 0x4F, DISABLE = 0x56,
        TRANSFORM = 0x39, ENCORE = 0x5A, PAIN_SPLIT = 0x5B, LOCK_ON = 0x5E, SLEEP_TALK = 0x61, FALSE_SWIPE = 0x65,
        HEAL_BELL = 0x66, NIGHTMARE = 0x6B, PROTECT = 0x6F, SPIKES = 0x70, PERISH_SONG = 0x72, SANDSTORM = 0x73,
        ENDURE = 0x74, FURY_CUTTER = 0x77, ATTRACT = 0x78, SAFEGUARD = 0x7C, BATON_PASS = 0x7F, PURSUIT = 0x80,
        RAPID_SPIN = 0x81, RAIN_DANCE = 0x88, SUNNY_DAY = 0x89, PSYCH_UP = 0x8F, FUTURE_SIGHT = 0x94, DEFENSE_CURL = 0x9C;
    private static final int STRUGGLE_MOVE = 165, VITAL_THROW = 233;
    private static final int RAIN = 1, SUN = 2, SAND = 3;
    private static final int KARATE_CHOP = 2, RAZOR_WIND_MOVE = 13, RAZOR_LEAF = 75, CRABHAMMER = 152, REST = 156, SLASH = 163,
        AEROBLAST = 177, CROSS_CHOP = 238;
    private static final int FIGHTING = 1, FLYING = 2, POISON_TYPE = 3, GROUND = 4, ROCK = 5, BUG = 6, GHOST = 7, STEEL = 8,
        FIRE = 9, WATER = 10, GRASS = 11, ELECTRIC = 12, PSYCHIC = 13, ICE = 14, DRAGON = 15, DARK = 16;

    // Status: 0 none. TOXIC_POISON gets worse each turn
    static final int POISONED = 1, TOXIC_POISON = 2, BURNED = 3, FROZEN = 4, PARALYZED = 5, ASLEEP = 6;
    // Stat stages, by the stats' numbers and two more
    private static final int ATTACK = 1, DEFENSE = 2, SPEED = 3, SPECIAL_ATTACK = 4, SPECIAL_DEFENSE = 5, AIM = 6, EVASION = 7;

    private static final int BRIGHT_POWDER = 0x03, QUICK_CLAW = 0x49, PSN_CURE = 0x4A, PRZ_CURE = 0x4E, BURNT_BERRY = 0x4F,
        ICE_BERRY = 0x50, KINGS_ROCK = 0x52, BITTER_BERRY = 0x53, MINT_BERRY = 0x54, MIRACLE_BERRY = 0x6D, FOCUS_BAND = 0x77,
        BERRY_JUICE = 0x8B, SCOPE_LENS = 0x8C, LEFTOVERS = 0x92, BERRY = 0xAD, GOLD_BERRY = 0xAE;

    private static int strengthens(int item) { // the type a held item makes a tenth stronger, -1 for none
        switch (item) {
            case 0x4C: return GROUND;
            case 0x4D: return FLYING;
            case 0x51: return POISON_TYPE;
            case 0x58: return BUG;
            case 0x5F: return WATER;
            case 0x60: return PSYCHIC;
            case 0x62: return FIGHTING;
            case 0x66: return DARK;
            case 0x68: case 0xAA: return 0;
            case 0x6B: return ICE;
            case 0x6C: return ELECTRIC;
            case 0x71: return GHOST;
            case 0x75: return GRASS;
            case 0x7D: return ROCK;
            case 0x8A: return FIRE;
            case 0x8F: return STEEL;
            case 0x90: return DRAGON;
            default: return -1;
        }
    }

    static final class Side {
        Fighter f;
        int hp, status, sleep, poison, confused, reflect, screen;
        int[] charging; // the move that comes next turn
        final int[] stages = new int[8];
        boolean seeded, recharging, flinched, bond, used; // used: the berry
        boolean rested;
        // Only in a live battle. Counters that run out hold the turns left
        int[] pp, locked;  // locked: the move it goes on with
        int lockFor, last = -1, disabled = -1, disabledFor, encored = -1, encoredFor, substitute, perish, count, protects,
            trapped, safeguard, gender, taken; // count: Rollout's or Fury Cutter's; taken: below 0 from a special move
        boolean cursed, nightmare, inLove, focused, curled, guarded, enduring, aimedAt;

        void start(Fighter fighter) {
            f = fighter;
            hp = f.stats[0];
            status = sleep = 0;
            used = rested = false;
            pp = null;
            enter();
        }

        void enter() {
            for (int i = 0; i < stages.length; i++) stages[i] = 0;
            confused = reflect = screen = 0;
            charging = null;
            seeded = recharging = flinched = bond = false;
            if (status == TOXIC_POISON) poison = 1;
            locked = null;
            last = disabled = encored = -1;
            lockFor = substitute = perish = count = protects = trapped = safeguard = taken = 0;
            cursed = nightmare = inLove = focused = curled = guarded = enduring = aimedAt = false;
        }

        void stopped() { // it could not move: what it was in the middle of is over
            charging = locked = null;
            count = 0;
        }
        int pp(int i) { return pp == null ? 1 : pp[i]; }
        int raised() {
            int sum = 0;
            for (int n : stages) sum += n;
            return sum;
        }

        double speed() { return f.stats[SPEED] * stage(stages[SPEED]) * (status == PARALYZED ? .25 : 1); }
        boolean is(int type) { return f.type1 == type || f.type2 == type; }
        void hurt(double damage) { hp -= Math.max(1, (int) damage); }
        void heal(double gain) { hp = Math.min(f.stats[0], hp + (int) gain); }
        void raise(int stat, int by) { stages[stat] = Math.max(-6, Math.min(6, stages[stat] + by)); }
    }

    private final DexIndex dex;
    private final Side[][] sides = new Side[2][6];
    private final int[] out = new int[2];
    private long seed = 1;

    Duel(DexIndex dex) {
        this.dex = dex;
        for (Side[] side : sides) for (int i = 0; i < 6; i++) side[i] = new Side();
    }

    void seed(long value) { seed = value * 0x9E3779B97F4A7C15L | 1; }

    private double random() { // (java.util.Random is slow for this many)
        seed ^= seed << 13;
        seed ^= seed >>> 7;
        seed ^= seed << 17;
        return (seed >>> 11) * 0x1p-53;
    }

    private int random(int n) { return (int) (random() * n); }

    // ---- what a move does ----

    private static double stage(int n) { return n >= 0 ? (2 + n) / 2.0 : 2.0 / (2 - n); }
    private static double aim(int n) { return n >= 0 ? (3 + n) / 3.0 : 3.0 / (3 - n); }

    private double effectiveness(int type, Side d) { return dex.multiplier(type, d.f.type1, d.f.type2) / 10.0; }

    private int power(Side a, int[] m) {
        switch (m[EFFECT]) {
            case MAGNITUDE: return 71;
            case PRESENT: return 40;
            case ROLLOUT: return !live ? 2 * m[POWER] : m[POWER] << Math.min(4, a.count) + (a.curled ? 1 : 0); // (it grows)
            case FURY_CUTTER: return live ? m[POWER] << Math.min(4, a.count) : m[POWER];
            case REVERSAL: {
                double left = a.hp / (double) a.f.stats[0];
                return left < .05 ? 200 : left < .1 ? 150 : left < .21 ? 100 : left < .35 ? 80 : left < .69 ? 40 : 20;
            }
            default: return m[POWER];
        }
    }

    private static double hits(int effect) {
        return effect == MULTI_HIT ? 3 : effect == TWO_HITS || effect == TWINEEDLE ? 2 : effect == TRIPLE_KICK ? 4.6 : 1;
    }

    private static boolean fixed(int[] m) { return m[POWER] < 0 || m[EFFECT] == HALF_HP || m[EFFECT] == PSYWAVE; }

    private static boolean charges(int effect) {
        return effect == RAZOR_WIND || effect == SKY_ATTACK || effect == SKULL_BASH || effect == SOLAR_BEAM || effect == FLY;
    }

    // One hit at its highest roll, 0 for a move without damage
    private double damage(Side a, Side d, int[] m, boolean critical) {
        int effect = m[EFFECT];
        if (m[POWER] == 0 || effect == COUNTER || effect == MIRROR_COAT || effect == KNOCK_OUT) return 0;
        boolean plain = live && (effect == FUTURE_SIGHT || m[NUMBER] == STRUGGLE_MOVE);
        double types = plain ? 1 : effectiveness(m[TYPE], d);
        if (types == 0) return 0;
        if (m[POWER] < 0) return m[POWER] == -1 ? a.f.level : -m[POWER];
        if (effect == HALF_HP) return d.hp / 2.0;
        if (effect == PSYWAVE) return a.f.level * .75;
        if (effect == DREAM_EATER && d.status != ASLEEP || effect == SNORE && a.status != ASLEEP) return 0;
        boolean physical = m[PHYSICAL] != 0;
        int with = physical ? ATTACK : SPECIAL_ATTACK, against = physical ? DEFENSE : SPECIAL_DEFENSE;
        double attack = a.f.stats[with], defense = Math.max(1, d.f.stats[against]);
        if (!critical) {
            attack *= stage(a.stages[with]);
            defense *= stage(d.stages[against]) * ((physical ? d.reflect : d.screen) > 0 ? 2 : 1);
        }
        if (physical && a.status == BURNED) attack /= 2;
        if (effect == EXPLODE) defense /= 2;
        double result = (2 * a.f.level / 5 + 2) * power(a, m) * attack / defense / 50;
        if (strengthens(a.f.item) == m[TYPE]) result *= 1.1;
        result = (critical ? 2 * result : result) + 2;
        if (live) {
            if (effect == FUTURE_SIGHT) return 2 * result; // (the table has half its power)
            if (plain) return result;
            if (weather == RAIN || weather == SUN) {
                if (m[TYPE] == WATER) result *= weather == RAIN ? 1.5 : .5;
                if (m[TYPE] == FIRE) result *= weather == SUN ? 1.5 : .5;
                if (effect == SOLAR_BEAM && weather == RAIN) result /= 2;
            }
            if (effect == PURSUIT && leaving) result *= 2;
        }
        return result * (a.is(m[TYPE]) ? 1.5 : 1) * types;
    }

    private double accuracy(Side a, Side d, int[] m) {
        if (live) {
            if (d.aimedAt && (m[EFFECT] != KNOCK_OUT || a.f.level >= d.f.level)) return 1;
            if (m[EFFECT] == THUNDER && weather == RAIN) return 1;
            if (m[EFFECT] == THUNDER && weather == SUN) return .5;
        }
        if (m[EFFECT] == KNOCK_OUT) return a.f.level < d.f.level ? 0 : .3;
        if (m[EFFECT] == NEVER_MISSES || m[ACCURACY] == 0) return 1;
        double result = m[ACCURACY] / 255.0 * aim(a.stages[AIM]) * aim(-d.stages[EVASION]);
        return Math.max(0, Math.min(1, d.f.item == BRIGHT_POWDER ? result - .08 : result));
    }

    private boolean canGet(Side d, int status, int type) {
        if (d.status != 0 || live && (d.safeguard > 0 || status == FROZEN && weather == SUN)) return false;
        switch (status) {
            case POISONED: case TOXIC_POISON: return !d.is(POISON_TYPE) && !d.is(STEEL);
            case BURNED: return !d.is(FIRE);
            case FROZEN: return !d.is(ICE);
            case PARALYZED: return effectiveness(type, d) > 0;
            default: { // asleep: one of a team at a time, by a move
                Side[] team = d == sides[0][out[0]] ? sides[0] : sides[1];
                for (Side s : team) if (s.f != null && s.hp > 0 && s.status == ASLEEP && !s.rested) return false;
                return true;
            }
        }
    }

    private void give(Side d, int status) {
        int item = d.used ? 0 : d.f.item;
        if (item == MIRACLE_BERRY || item == PRZ_CURE && status == PARALYZED || item == MINT_BERRY && status == ASLEEP ||
            item == PSN_CURE && status <= TOXIC_POISON || item == BURNT_BERRY && status == FROZEN ||
            item == ICE_BERRY && status == BURNED) {
            d.used = true;
            return;
        }
        d.status = status;
        d.rested = false;
        if (status == ASLEEP) d.sleep = 2 + random(3); // one to three turns lost
        if (status == TOXIC_POISON) d.poison = 1;
    }

    private void confuse(Side d) {
        if (d.confused > 0 || live && d.safeguard > 0) return;
        if (!d.used && (d.f.item == BITTER_BERRY || d.f.item == MIRACLE_BERRY)) d.used = true;
        else d.confused = 2 + random(4);
    }

    // ---- choosing ----

    // How good a move looks now: the share of the target's HP, more for a win, and what a status move is worth
    private double worth(Side a, Side d, int[] m) {
        int effect = m[EFFECT];
        if (live && d.substitute > 0 && !attacks(m) && !self(a, effect)) return .01;
        if (effect == FUTURE_SIGHT && live && future[side(a)] > 0) return 0;
        double sure = accuracy(a, d, m), health = a.hp / (double) a.f.stats[0];
        if (effect == KNOCK_OUT) return effectiveness(m[TYPE], d) > 0 ? .9 * sure : 0;
        double expected = damage(a, d, m, false) * (fixed(m) ? 1 : .925) * hits(effect);
        if (expected > 0) {
            if (d.substitute > 0) return (.5 * Math.min(1, expected / d.substitute) + 1e-4 * expected) * sure;
            double share = Math.min(1, expected / Math.max(1, d.hp)), result = share * sure;
            if (share >= 1) result += sure * (effect == FIRST ? .8 : .5);
            else if (charges(effect) && !(live && effect == SOLAR_BEAM && weather == SUN) || effect == RECHARGE) result *= .55;
            if (effect == EXPLODE) result -= health > .5 ? .45 : .05;
            if (effect == DRAIN) result += .1 * (1 - health);
            if (effect == RECOIL) result -= .03;
            return result;
        }
        if (effect >= ATTACK_UP2 && effect <= EVASION_UP2 || effect >= ATTACK_UP && effect <= EVASION_UP) {
            boolean two = effect >= ATTACK_UP2;
            int stat = effect - (two ? ATTACK_UP2 : ATTACK_UP) + 1;
            if (stat == SPEED) return a.speed() < d.speed() && health > .6 ? .3 : 0;
            if (health < .7 || a.stages[stat] >= 2) return 0;
            return stat == ATTACK || stat == SPECIAL_ATTACK ? two ? .4 : .2 : .12;
        }
        if (effect >= ATTACK_DOWN2 && effect <= EVASION_DOWN2) {
            int stat = effect - ATTACK_DOWN2 + 1;
            if (stat == SPEED) return a.speed() < d.speed() ? .3 * sure : 0;
            return d.stages[stat] > -2 ? .22 * sure : 0;
        }
        switch (effect) {
            case SLEEP: return canGet(d, ASLEEP, 0) ? .75 * sure : 0;
            case TOXIC: return canGet(d, TOXIC_POISON, 0) && 2 * d.hp > d.f.stats[0] ? .4 * sure : 0;
            case POISON: return canGet(d, POISONED, 0) ? .25 * sure : 0;
            case PARALYZE: return canGet(d, PARALYZED, m[TYPE]) ? (d.speed() > a.speed() ? .5 : .3) * sure : 0;
            case CONFUSE: case SWAGGER: return d.confused == 0 ? .35 * sure : 0;
            case LEECH_SEED: return !d.seeded && !d.is(GRASS) ? .35 * sure : 0;
            case HEAL: case SUN_HEAL: case SUN_HEAL + 1: case MOON_HEAL: return health < (m[NUMBER] == REST ? .35 : .45) ? .7 : 0;
            case REFLECT: return a.reflect == 0 ? .25 : 0;
            case LIGHT_SCREEN: return a.screen == 0 ? .25 : 0;
            case DESTINY_BOND: return health < .25 ? .3 : 0;
            case CURSE:
                if (live && a.is(GHOST)) return !d.cursed && health > .55 ? .4 : 0;
                return !a.is(GHOST) && health > .7 && a.stages[ATTACK] < 2 ? .25 : 0;
            case BELLY_DRUM: return health > .9 ? .35 : 0;
            default: return live ? special(a, d, m, sure, health) : .02;
        }
    }

    private int[] choose(Side a, Side d, double chance) {
        int[] best = null;
        double top = -2;
        if (live && a.encored >= 0) return a.f.moves[a.encored];
        for (int i = 0; i < a.f.moves.length; i++) {
            int[] m = a.f.moves[i];
            if (live && !can(a, i)) continue;
            double x = worth(a, d, m) + chance * random();
            if (x <= top) continue;
            top = x;
            best = m;
        }
        return best == null && live ? STRUGGLE : best;
    }

    // ---- a turn ----

    private void act(Side a, Side d, int[] m, boolean first) {
        if (a.hp <= 0 || d.hp <= 0) return;
        a.bond = false;
        if (a.recharging) {
            a.recharging = false;
            return;
        }
        if (a.status == ASLEEP) {
            if (--a.sleep > 0) return;
            a.status = 0;
        }
        if (a.status == FROZEN) {
            if (random() >= .1) return;
            a.status = 0;
        }
        if (a.flinched) return;
        if (a.confused > 0 && --a.confused > 0 && random() < .5) {
            a.charging = null;
            a.hurt((2 * a.f.level / 5 + 2) * 40.0 * a.f.stats[ATTACK] * stage(a.stages[ATTACK]) /
                   (Math.max(1, a.f.stats[DEFENSE]) * stage(a.stages[DEFENSE])) / 50 + 2);
            return;
        }
        if (a.status == PARALYZED && random() < .25) {
            a.charging = null;
            return;
        }
        if (m == null) return;
        int effect = m[EFFECT];
        if (a.charging == null && charges(effect)) {
            a.charging = m;
            return;
        }
        a.charging = null;
        if (d.charging != null && d.charging[EFFECT] == FLY && effect != NEVER_MISSES) return;
        if (effect == EXPLODE) a.hp = 0;
        if (!own(effect) && random() >= accuracy(a, d, m)) {
            if (effect == JUMP_KICK) a.hurt(damage(a, d, m, false) / 8);
        } else if (effect == KNOCK_OUT) {
            if (effectiveness(m[TYPE], d) > 0) d.hp = 0;
        } else if (damage(a, d, m, false) > 0) {
            strike(a, d, m, first);
        } else {
            status(a, d, m);
        }
    }

    private static boolean own(int effect) { // it works on its user and cannot miss
        return effect >= ATTACK_UP && effect <= EVASION_UP || effect >= ATTACK_UP2 && effect <= EVASION_UP2 || effect == HEAL ||
               effect >= SUN_HEAL && effect <= MOON_HEAL || effect == REFLECT || effect == LIGHT_SCREEN ||
               effect == DESTINY_BOND || effect == CURSE || effect == BELLY_DRUM;
    }

    private static final int[] MANY = { 2, 2, 2, 3, 3, 3, 4, 5 };

    private void strike(Side a, Side d, int[] m, boolean first) {
        int effect = m[EFFECT], n = m[NUMBER];
        int times = effect == MULTI_HIT ? MANY[random(8)] : effect == TRIPLE_KICK ? 3 : (int) hits(effect);
        boolean sharp = n == KARATE_CHOP || n == RAZOR_WIND_MOVE || n == RAZOR_LEAF || n == CRABHAMMER || n == SLASH ||
                        n == AEROBLAST || n == CROSS_CHOP;
        double critical = (sharp ? .25 : .0625) * (a.f.item == SCOPE_LENS ? 1.6 : 1), total = 0;
        if (live) critical = CRITICAL[(a.focused ? 1 : 0) + (sharp ? 2 : 0) + (a.f.item == SCOPE_LENS ? 1 : 0)] / 256.0;
        for (int i = 0; i < times; i++) {
            double x = fixed(m) ? damage(a, d, m, false)
                                : damage(a, d, m, random() < critical) * (217 + random(39)) / 255;
            total += effect == TRIPLE_KICK ? x * (i + 1) : x;
        }
        if (d.substitute > 0) { // it takes the hit and what would come with it
            total = Math.min(d.substitute, Math.max(1, (int) total));
            d.substitute -= (int) total;
            if (effect == RECOIL) a.hurt(total / 4);
            if (effect == RECHARGE) a.recharging = true;
            return;
        }
        int before = d.hp;
        d.hurt(total);
        if (live && d.hp <= 0 && before > 0 && (d.enduring || effect == FALSE_SWIPE)) d.hp = 1;
        if (d.hp <= 0 && d.f.item == FOCUS_BAND && random() < .12) d.hp = 1;
        total = Math.min(before, total);
        if (effect == DRAIN || effect == DREAM_EATER) a.heal(total / 2);
        if (effect == RECOIL) a.hurt(total / 4);
        if (effect == RECHARGE) a.recharging = true;
        if (!live && effect == RAMPAGE && random() < .33) confuse(a);
        if (d.hp <= 0) {
            if (d.bond) a.hp = 0;
            return;
        }
        if (live) struck(a, d, m, before - d.hp);
        if (a.f.item == KINGS_ROCK && first && random() < .12) d.flinched = true;
        if (random() * 255 < m[CHANCE]) besides(a, d, m, first);
    }

    private void besides(Side a, Side d, int[] m, boolean first) {
        int effect = m[EFFECT];
        boolean same = d.is(m[TYPE]);
        if (effect >= ATTACK_DOWN_HIT && effect <= ACCURACY_DOWN_HIT) {
            d.raise(effect - ATTACK_DOWN_HIT + 1, -1);
            return;
        }
        switch (effect) {
            case POISON_HIT: case TWINEEDLE: if (canGet(d, POISONED, 0)) give(d, POISONED); break;
            case BURN_HIT: case FLAME_WHEEL: case SACRED_FIRE: if (!same && canGet(d, BURNED, 0)) give(d, BURNED); break;
            case FREEZE_HIT: if (canGet(d, FROZEN, 0)) give(d, FROZEN); break;
            case PARALYZE_HIT: case THUNDER: if (!same && canGet(d, PARALYZED, m[TYPE])) give(d, PARALYZED); break;
            case TRI_ATTACK: {
                int status = BURNED + random(3);
                if (canGet(d, status, m[TYPE])) give(d, status);
                break;
            }
            case FLINCH_HIT: case SKY_ATTACK: case TWISTER: case STOMP: if (first) d.flinched = true; break;
            case CONFUSE_HIT: confuse(d); break;
            case DEFENSE_UP_HIT: a.raise(DEFENSE, 1); break;
            case ATTACK_UP_HIT: a.raise(ATTACK, 1); break;
            case ALL_UP_HIT: for (int i = ATTACK; i <= SPECIAL_DEFENSE; i++) a.raise(i, 1); break;
            default: break;
        }
    }

    private void status(Side a, Side d, int[] m) {
        int effect = m[EFFECT], full = a.f.stats[0];
        if (live && changes(a, d, m)) return;
        if (effect >= ATTACK_UP && effect <= EVASION_UP) a.raise(effect - ATTACK_UP + 1, 1);
        else if (effect >= ATTACK_UP2 && effect <= EVASION_UP2) a.raise(effect - ATTACK_UP2 + 1, 2);
        else if (effect >= ATTACK_DOWN && effect <= EVASION_DOWN) d.raise(effect - ATTACK_DOWN + 1, -1);
        else if (effect >= ATTACK_DOWN2 && effect <= EVASION_DOWN2) d.raise(effect - ATTACK_DOWN2 + 1, -2);
        else switch (effect) {
            case SLEEP: if (canGet(d, ASLEEP, 0)) give(d, ASLEEP); break;
            case TOXIC: if (canGet(d, TOXIC_POISON, 0)) give(d, TOXIC_POISON); break;
            case POISON: if (canGet(d, POISONED, 0)) give(d, POISONED); break;
            case PARALYZE: if (canGet(d, PARALYZED, m[TYPE])) give(d, PARALYZED); break;
            case SWAGGER: d.raise(ATTACK, 2); confuse(d); break;
            case CONFUSE: confuse(d); break;
            case LEECH_SEED: if (!d.is(GRASS)) d.seeded = true; break;
            case HEAL: case SUN_HEAL: case SUN_HEAL + 1: case MOON_HEAL:
                if (m[NUMBER] == REST) {
                    a.hp = full;
                    a.status = ASLEEP;
                    a.sleep = 3;
                    a.rested = true;
                } else {
                    a.heal(full / 2.0);
                }
                break;
            case REFLECT: a.reflect = 5; break;
            case LIGHT_SCREEN: a.screen = 5; break;
            case DESTINY_BOND: a.bond = true; break;
            case CURSE:
                if (a.is(GHOST)) break;
                a.raise(ATTACK, 1);
                a.raise(DEFENSE, 1);
                a.raise(SPEED, -1);
                break;
            case BELLY_DRUM:
                if (2 * a.hp <= full) break;
                a.hp -= full / 2;
                a.stages[ATTACK] = 6;
                break;
            default: break;
        }
    }

    private static void end(Side a, Side d) {
        if (a.hp <= 0) return;
        double full = a.f.stats[0];
        if (a.status == POISONED || a.status == BURNED) a.hurt(full / 8);
        if (a.status == TOXIC_POISON) a.hurt(full / 16 * a.poison++);
        if (a.hp > 0 && a.seeded) {
            a.hurt(full / 8);
            if (d.hp > 0) d.heal(full / 8);
        }
        if (a.hp <= 0) return;
        int item = a.f.item;
        if (item == LEFTOVERS) a.heal(full / 16);
        if (!a.used && 2 * a.hp < full && (item == BERRY || item == GOLD_BERRY || item == BERRY_JUICE)) {
            a.heal(item == BERRY ? 10 : item == GOLD_BERRY ? 30 : 20);
            a.used = true;
        }
        if (a.reflect > 0) a.reflect--;
        if (a.screen > 0) a.screen--;
        a.flinched = false;
    }

    private void turn(Side a, Side b) {
        int[] mine = a.charging != null ? a.charging : choose(a, b, .02), theirs = b.charging != null ? b.charging : choose(b, a, .1);
        int ahead = (mine != null && mine[EFFECT] == FIRST ? 1 : 0) - (theirs != null && theirs[EFFECT] == FIRST ? 1 : 0);
        double fast = a.speed(), other = b.speed();
        if (a.f.item == QUICK_CLAW && random() < .23) fast = 1e6;
        if (b.f.item == QUICK_CLAW && random() < .23) other = 1e6;
        if (ahead != 0 ? ahead > 0 : fast != other ? fast > other : random() < .5) {
            act(a, b, mine, true);
            act(b, a, theirs, false);
        } else {
            act(b, a, theirs, true);
            act(a, b, mine, false);
        }
        end(a, b);
        end(b, a);
    }

    // ---- a battle that goes on from where it is (for BattleAdvice) ----

    // A Pokémon as it stands now. What the player cannot know (how long it sleeps, for example) is drawn anew each game.
    static final class Now {
        Fighter f;
        int hp, status, poison;                // status as above; poison: Toxic's next damage in sixteenths
        int[] pp;                              // null: not counted
        int[] stages = new int[8];             // from ATTACK on
        int substitute, gender;                // HP of the doll; 1 male, 2 female
        int last = -1, disabled = -1, encored = -1; // places of moves
        int[] charging, locked;                // the move that comes this turn; the one it goes on with (Outrage, Rollout)
        int count, protects, perish;           // as in Side
        boolean confused, seeded, recharging, cursed, nightmare, inLove, focused, curled, aimedAt, trapped;
    }

    static final class Position {
        Now[] own, foe;                        // foe: those that were out. Six at most, the fainted ones may be left out
        int active, foeActive;
        Fighter[] hidden = {};                 // who else the opponent may have brought,
        int hiddenCount;                       // and how many of them it did
        boolean replacing;                     // the next own one comes in before the turn,
        boolean passing;                       // by Baton Pass
        boolean held;                          // it cannot be switched out
        int weather, weatherFor;               // 1 rain, 2 sun, 3 sandstorm
        final int[] reflect = new int[2], screen = new int[2], safeguard = new int[2]; // turns left: own, foe
        final int[] future = new int[2], futureDamage = new int[2]; // Future Sight used by that side
        final boolean[] spikes = new boolean[2];
    }

    // Options: 0 to 3 a move, from SWITCH on one of own, WAIT when no move has PP (Struggle).
    static final int SWITCH = 10, WAIT = -1;
    private static final int LONGEST = 100;
    private static final double TURN = .001;
    private static final int[] STRUGGLE = { 0, 50, 255, 1, RECOIL, 0, STRUGGLE_MOVE };
    private static final int[] CRITICAL = { 17, 32, 64, 85, 128 }; // out of 256, by stage

    private boolean live;
    private Position at;
    private final int[] size = new int[2], future = new int[2], futureDamage = new int[2];
    private final boolean[] spikes = new boolean[2];
    private int weather, weatherFor, turns;
    private boolean leaving; // the target is being switched out (Pursuit)

    void position(Position p) { at = p; }

    private int side(Side a) { return a == sides[0][out[0]] ? 0 : 1; }
    private static boolean attacks(int[] m) { return m[POWER] != 0 || m[EFFECT] == KNOCK_OUT; }
    private static boolean can(Side a, int i) {
        return a.f.moves[i][NUMBER] != 0 && i != a.disabled && (a.pp == null || a.pp[i] > 0);
    }

    // Whether a move leaves the target alone: Protect, Substitute and a miss do not matter
    private static boolean self(Side a, int effect) {
        switch (effect) {
            case HAZE: case FOCUS_ENERGY: case SUBSTITUTE: case SLEEP_TALK: case HEAL_BELL: case PROTECT: case SPIKES:
            case PERISH_SONG: case SANDSTORM: case ENDURE: case SAFEGUARD: case BATON_PASS: case RAIN_DANCE: case SUNNY_DAY:
            case PSYCH_UP: case DEFENSE_CURL: return true;
            case CURSE: return !a.is(GHOST);
            default: return own(effect);
        }
    }

    private static int priority(int[] m) {
        if (m == null) return 1;
        switch (m[EFFECT]) {
            case PROTECT: case ENDURE: return 3;
            case FIRST: return 2;
            case ROAR: case COUNTER: case MIRROR_COAT: return 0;
            default: return m[NUMBER] == VITAL_THROW ? 0 : 1;
        }
    }

    private boolean reserve(int s) {
        for (int i = 0; i < size[s]; i++) if (i != out[s] && sides[s][i].hp > 0) return true;
        return false;
    }

    private static boolean uses(Side a, int type) {
        for (int[] m : a.f.moves) if (m[POWER] > 0 && m[TYPE] == type) return true;
        return false;
    }

    // worth() for what only a live battle has
    private double special(Side a, Side d, int[] m, double sure, double health) {
        int s = side(a);
        switch (m[EFFECT]) {
            case PROTECT: return a.protects > 0 ? 0 : d.charging != null ? .5 : d.seeded || d.cursed || d.status == TOXIC_POISON ? .2 : .03;
            case SUBSTITUTE: return a.substitute <= 0 && health > .5 ? .2 : 0;
            case RAIN_DANCE: return weather != RAIN && uses(a, WATER) && !uses(d, WATER) ? .25 : 0;
            case SUNNY_DAY: return weather != SUN && uses(a, FIRE) && !uses(d, FIRE) ? .25 : 0;
            case SANDSTORM: return weather != SAND && safe(a) && !safe(d) ? .2 : 0;
            case SPIKES: return !spikes[1 - s] && reserve(1 - s) ? .3 : 0;
            case ROAR: return d.raised() > 1 && reserve(1 - s) ? .4 : .01;
            case BATON_PASS: return a.raised() > 1 && reserve(s) ? .35 : .01;
            case PAIN_SPLIT: {
                double half = (a.hp + d.hp) / 2.0;
                return Math.max(0, .8 * sure * ((half - a.hp) / a.f.stats[0] + (d.hp - half) / d.f.stats[0]));
            }
            case HEAL_BELL: {
                double ill = a.status != 0 ? .3 : 0;
                for (int i = 0; i < size[s]; i++) if (i != out[s] && sides[s][i].hp > 0 && sides[s][i].status != 0) ill += .15;
                return ill;
            }
            case ATTRACT: return !d.inLove && a.gender * d.gender == 2 ? .35 * sure : 0;
            case NIGHTMARE: return d.status == ASLEEP && !d.nightmare ? .4 : 0;
            case SAFEGUARD: return a.safeguard == 0 ? .08 : 0;
            case FOCUS_ENERGY: return a.focused ? 0 : .12;
            case DEFENSE_CURL: return a.stages[DEFENSE] < 2 && health > .7 ? .1 : 0;
            case HAZE: case PSYCH_UP: return d.raised() - a.raised() > 1 ? .3 : 0;
            case ENCORE: return d.encored < 0 && d.last >= 0 && d.pp(d.last) > 0 ? (attacks(d.f.moves[d.last]) ? .1 : .35) * sure : 0;
            case DISABLE: return d.disabled < 0 && d.last >= 0 ? .2 * sure : 0;
            case LOCK_ON: return d.aimedAt ? 0 : .1;
            case SLEEP_TALK: return a.status == ASLEEP ? .5 : 0;
            case TRANSFORM: return .3;
            case COUNTER: case MIRROR_COAT: return .2;
            default: return .02;
        }
    }

    private static boolean safe(Side a) { return a.is(ROCK) || a.is(GROUND) || a.is(STEEL); } // in a sandstorm

    // The next one of a side comes in
    private void enter(int s, int i, boolean pass) {
        Side old = sides[s][out[s]], next = sides[s][i], other = sides[1 - s][out[1 - s]];
        int reflect = old.reflect, screen = old.screen, safeguard = old.safeguard;
        if (next.status == TOXIC_POISON) next.status = POISONED;
        next.enter();
        next.reflect = reflect;
        next.screen = screen;
        next.safeguard = safeguard;
        if (pass) {
            System.arraycopy(old.stages, 0, next.stages, 0, old.stages.length);
            next.confused = old.confused;
            next.substitute = old.substitute;
            next.seeded = old.seeded;
            next.cursed = old.cursed;
            next.perish = old.perish;
            next.focused = old.focused;
            next.aimedAt = old.aimedAt;
        }
        other.trapped = 0;
        other.inLove = false;
        out[s] = i;
        if (spikes[s] && !next.is(FLYING)) next.hurt(next.f.stats[0] / 8);
    }

    private int next(int s) { // who suits best against the one that is out, -1 without any
        Side against = sides[1 - s][out[1 - s]];
        int best = -1;
        double top = 0;
        for (int i = 0; i < size[s]; i++) {
            if (i == out[s] || sides[s][i].hp <= 0) continue;
            double x = match(sides[s][i], against);
            if (best >= 0 && x <= top) continue;
            best = i;
            top = x;
        }
        return best;
    }

    // As act(), in the order of BattleTurn_CheckMoveStatus
    private void play(int s, int[] m, boolean first) {
        Side a = sides[s][out[s]], d = sides[1 - s][out[1 - s]];
        if (a.hp <= 0 || d.hp <= 0) return;
        a.bond = false;
        if (a.recharging) {
            a.recharging = false;
            a.stopped();
            return;
        }
        int effect = m == null ? 0 : m[EFFECT];
        if (a.status == ASLEEP) {
            if (--a.sleep > 0) {
                if (effect != SNORE && effect != SLEEP_TALK) {
                    a.stopped();
                    return;
                }
            } else {
                a.status = 0;
                a.nightmare = false;
            }
        }
        if (a.status == FROZEN) {
            if (effect != FLAME_WHEEL && effect != SACRED_FIRE) return;
            a.status = 0;
        }
        if (a.flinched) {
            a.stopped();
            return;
        }
        if (a.disabled >= 0 && --a.disabledFor <= 0) a.disabled = -1;
        if (a.confused > 0 && --a.confused > 0 && random() < .5) {
            a.stopped();
            a.hurt((2 * a.f.level / 5 + 2) * 40.0 * a.f.stats[ATTACK] * stage(a.stages[ATTACK]) /
                   (Math.max(1, a.f.stats[DEFENSE]) * stage(a.stages[DEFENSE])) / 50 + 2);
            return;
        }
        if (a.inLove && random() < .5 || m != null && a.disabled >= 0 && a.f.moves[a.disabled] == m ||
            a.status == PARALYZED && random() < .25) {
            a.stopped();
            return;
        }
        if (m == null) return;
        boolean goesOn = a.charging != null || a.locked != null;
        if (!goesOn) {
            for (int i = 0; i < a.f.moves.length; i++) {
                if (a.f.moves[i] != m) continue;
                if (a.pp != null) a.pp[i]--;
                if (effect != FURY_CUTTER || a.last != i) a.count = 0;
                a.last = i;
            }
        }
        if (effect != PROTECT && effect != ENDURE) a.protects = 0;
        if (effect == SLEEP_TALK) {
            m = a.status == ASLEEP ? talk(a) : null;
            if (m == null) return;
            effect = m[EFFECT];
        } else if (a.charging == null && charges(effect) && !(effect == SOLAR_BEAM && weather == SUN)) {
            a.charging = m;
            if (effect == SKULL_BASH) a.raise(DEFENSE, 1);
            return;
        }
        a.charging = null;
        boolean self = self(a, effect);
        if (effect == EXPLODE) a.hp = 0;
        if (!self && (d.guarded || d.charging != null && d.charging[EFFECT] == FLY && effect != NEVER_MISSES && !d.aimedAt ||
                      random() >= accuracy(a, d, m))) {
            if (effect == JUMP_KICK && !d.guarded) a.hurt(damage(a, d, m, false) / 8);
            if (effect == ROLLOUT || effect == FURY_CUTTER) a.stopped();
            return;
        }
        if (!self) d.aimedAt = false;
        if (effect == KNOCK_OUT) {
            if (effectiveness(m[TYPE], d) == 0) return;
            if (d.substitute > 0) d.substitute = 0;
            else d.hp = d.enduring ? 1 : 0;
        } else if (effect == COUNTER || effect == MIRROR_COAT) {
            int back = effect == COUNTER ? a.taken : -a.taken;
            if (!first && back > 0 && effectiveness(m[TYPE], d) > 0) d.hurt(2 * back);
        } else if (effect == FUTURE_SIGHT) {
            if (future[s] > 0) return;
            future[s] = 3;
            futureDamage[s] = (int) (damage(a, d, m, false) * (217 + random(39)) / 255);
        } else if (damage(a, d, m, false) > 0) {
            strike(a, d, m, first);
            if (effect == FURY_CUTTER) a.count++;
            if (effect == ROLLOUT) {
                a.locked = m;
                if (++a.count >= 5) a.stopped();
            }
            if (effect == RAMPAGE) {
                if (a.locked == null) {
                    a.locked = m;
                    a.lockFor = 1 + random(2);
                } else if (--a.lockFor <= 0) {
                    a.locked = null;
                    confuse(a);
                }
            }
        } else if (effect == BATON_PASS) {
            int i = next(s);
            if (i >= 0) enter(s, i, true);
        } else if (effect == ROAR) {
            if (first || !reserve(1 - s)) return;
            int i;
            do i = random(size[1 - s]); while (i == out[1 - s] || sides[1 - s][i].hp <= 0);
            enter(1 - s, i, false);
        } else {
            status(a, d, m);
        }
    }

    private int[] talk(Side a) { // Sleep Talk's choice
        int[] found = null;
        int n = 0;
        for (int i = 0; i < a.f.moves.length; i++) {
            int[] m = a.f.moves[i];
            if (m[NUMBER] == 0 || i == a.disabled || m[EFFECT] == SLEEP_TALK || charges(m[EFFECT])) continue;
            if (random(++n) == 0) found = m;
        }
        return found;
    }

    // After a hit that reached the target itself
    private void struck(Side a, Side d, int[] m, int damage) {
        int effect = m[EFFECT];
        d.taken = m[PHYSICAL] != 0 ? damage : -damage;
        if (d.status == FROZEN && (effect == BURN_HIT || effect == FLAME_WHEEL || effect == SACRED_FIRE)) d.status = 0;
        if (effect == TRAP && d.trapped == 0) d.trapped = 3 + random(4);
        if (effect == RAPID_SPIN) {
            a.seeded = false;
            a.trapped = 0;
            spikes[side(a)] = false;
        }
    }

    // status() for what only a live battle has; true when nothing else is to be done
    private boolean changes(Side a, Side d, int[] m) {
        int effect = m[EFFECT], full = a.f.stats[0], s = side(a);
        if (d.substitute > 0 && !self(a, effect)) return true;
        switch (effect) {
            case PROTECT: case ENDURE: {
                boolean works = a.substitute <= 0 && a.taken == 0 && random() < 1.0 / (1 << Math.min(8, a.protects));
                a.protects = works ? a.protects + 1 : 0;
                if (effect == PROTECT) a.guarded = works;
                else a.enduring = works;
                return true;
            }
            case SUBSTITUTE:
                if (a.substitute > 0 || a.hp <= full / 4) return true;
                a.hp -= full / 4;
                a.substitute = full / 4;
                a.trapped = 0;
                return true;
            case RAIN_DANCE: case SUNNY_DAY: case SANDSTORM: {
                int next = effect == RAIN_DANCE ? RAIN : effect == SUNNY_DAY ? SUN : SAND;
                if (next == SAND && weather == SAND) return true;
                weather = next;
                weatherFor = 5;
                return true;
            }
            case SPIKES: spikes[1 - s] = true; return true;
            case PERISH_SONG:
                if (!reserve(s)) return true;
                if (a.perish == 0) a.perish = 4;
                if (d.perish == 0) d.perish = 4;
                return true;
            case PAIN_SPLIT: {
                int half = (a.hp + d.hp) / 2;
                a.hp = Math.max(1, Math.min(full, half));
                d.hp = Math.max(1, Math.min(d.f.stats[0], half));
                return true;
            }
            case HEAL_BELL:
                for (int i = 0; i < size[s]; i++) sides[s][i].status = 0;
                a.nightmare = false;
                return true;
            case ATTRACT: if (a.gender * d.gender == 2) d.inLove = true; return true;
            case NIGHTMARE: if (d.status == ASLEEP) d.nightmare = true; return true;
            case SAFEGUARD: if (a.safeguard == 0) a.safeguard = 5; return true;
            case FOCUS_ENERGY: a.focused = true; return true;
            case DEFENSE_CURL: a.raise(DEFENSE, 1); a.curled = true; return true;
            case HAZE:
                java.util.Arrays.fill(a.stages, 0);
                java.util.Arrays.fill(d.stages, 0);
                return true;
            case PSYCH_UP: System.arraycopy(d.stages, 0, a.stages, 0, 8); return true;
            case ENCORE: {
                if (d.encored >= 0 || d.last < 0 || d.pp(d.last) <= 0) return true;
                int e = d.f.moves[d.last][EFFECT];
                if (e == ENCORE) return true;
                d.encored = d.last;
                d.encoredFor = 3 + random(4);
                return true;
            }
            case DISABLE:
                if (d.disabled >= 0 || d.last < 0 || d.pp(d.last) <= 0) return true;
                d.disabled = d.last;
                d.disabledFor = 2 + random(7);
                return true;
            case LOCK_ON: d.aimedAt = true; return true;
            case TRANSFORM: {
                Fighter f = new Fighter();
                f.species = d.f.species;
                f.level = a.f.level;
                f.item = a.f.item;
                f.type1 = d.f.type1;
                f.type2 = d.f.type2;
                f.stats = d.f.stats.clone();
                f.stats[0] = full;
                f.moves = d.f.moves;
                a.f = f;
                a.pp = new int[f.moves.length];
                java.util.Arrays.fill(a.pp, 5);
                a.last = a.disabled = a.encored = -1;
                System.arraycopy(d.stages, 0, a.stages, 0, 8);
                return true;
            }
            case CURSE:
                if (!a.is(GHOST)) return false;
                if (d.cursed) return true;
                a.hurt(full / 2);
                d.cursed = true;
                return true;
            case SUN_HEAL: case SUN_HEAL + 1: case MOON_HEAL:
                a.heal(weather == 0 ? full / 2 : weather == SUN ? full : full / 4);
                return true;
            case LEECH_SEED: if (d.seeded) return true; return false;
            case HEAL: return a.hp >= full; // (Rest fails too)
            default: return false;
        }
    }

    // What hurts a Pokémon right after its own action
    private void after(int s) {
        Side a = sides[s][out[s]], d = sides[1 - s][out[1 - s]];
        int full = a.f.stats[0];
        if (a.status == POISONED || a.status == BURNED) a.hurt(full / 8);
        if (a.status == TOXIC_POISON) a.hurt(full / 16 * a.poison++);
        if (a.hp > 0 && a.seeded) {
            a.hurt(full / 8);
            d.heal(full / 8);
        }
        if (a.hp > 0 && a.nightmare && a.status == ASLEEP) a.hurt(full / 4);
        if (a.hp > 0 && a.cursed) a.hurt(full / 4);
    }

    // As Battle_ProcessEndOfTurnEffects
    private void finish() {
        for (int s = 0; s < 2; s++) {
            Side d = sides[1 - s][out[1 - s]];
            if (future[s] == 0 || --future[s] > 0 || d.hp <= 0) continue;
            if (random() < .9) { // (it can miss)
                if (d.substitute > 0) d.substitute = Math.max(0, d.substitute - futureDamage[s]);
                else d.hurt(futureDamage[s]);
            }
        }
        if (weather != 0 && --weatherFor <= 0) weather = 0;
        for (int s = 0; s < 2; s++) {
            Side a = sides[s][out[s]];
            int full = a.f.stats[0], item = a.f.item;
            if (a.hp > 0 && weather == SAND && !safe(a)) a.hurt(full / 8);
            if (a.hp > 0 && a.trapped > 0 && a.substitute <= 0 && --a.trapped > 0) a.hurt(full / 16);
            if (a.hp > 0 && a.perish > 0 && --a.perish == 0) a.hp = 0;
            a.flinched = a.guarded = a.enduring = false;
            a.taken = 0;
            if (a.reflect > 0) a.reflect--;
            if (a.screen > 0) a.screen--;
            if (a.safeguard > 0) a.safeguard--;
            if (a.hp <= 0) continue;
            if (item == LEFTOVERS) a.heal(full / 16);
            if (a.status == FROZEN && random() < .1) a.status = 0;
            if (!a.used && 2 * a.hp < full && (item == BERRY || item == GOLD_BERRY || item == BERRY_JUICE)) {
                a.heal(item == BERRY ? 10 : item == GOLD_BERRY ? 30 : 20);
                a.used = true;
            }
            if (a.encored >= 0 && (--a.encoredFor <= 0 || a.pp(a.encored) <= 0)) a.encored = -1;
        }
    }

    @Override public double attack(int option) {
        if (option < 0) return 0; // Struggle
        int[] m = at.own[at.active].f.moves[option];
        if (at.own[at.active].status == FROZEN && m[EFFECT] != FLAME_WHEEL && m[EFFECT] != SACRED_FIRE) return Double.NaN;
        if (!attacks(m) && !(m[EFFECT] == SLEEP_TALK && at.own[at.active].status == ASLEEP)) return Double.NaN;
        prepare(0);
        return worth(sides[0][out[0]], sides[1][out[1]], m);
    }

    // Whether a move can do nothing, or as good as nothing, as things stand
    private static boolean idle(Now a, Now d, int[] m) {
        int effect = m[EFFECT];
        if (attacks(m)) return false;
        if (effect >= ATTACK_UP && effect <= EVASION_UP) return a.stages[effect - ATTACK_UP + 1] >= 6;
        if (effect >= ATTACK_UP2 && effect <= EVASION_UP2) return a.stages[effect - ATTACK_UP2 + 1] >= 6;
        if (effect >= ATTACK_DOWN && effect <= EVASION_DOWN) return d.substitute > 0 || d.stages[effect - ATTACK_DOWN + 1] <= -6;
        if (effect >= ATTACK_DOWN2 && effect <= EVASION_DOWN2) return d.substitute > 0 || d.stages[effect - ATTACK_DOWN2 + 1] <= -6;
        switch (effect) {
            case HEAL: case SUN_HEAL: case SUN_HEAL + 1: case MOON_HEAL: // (for less than a sixth it is no use giving up a turn)
                return 6 * a.hp > 5 * a.f.stats[0] && (m[NUMBER] != REST || a.status == 0 || a.hp >= a.f.stats[0]);
            case SLEEP: case TOXIC: case POISON: case PARALYZE: return d.status != 0 || d.substitute > 0;
            case CONFUSE: return d.confused || d.substitute > 0;
            case LEECH_SEED: return d.seeded || d.substitute > 0 || d.f.type1 == GRASS || d.f.type2 == GRASS;
            case SUBSTITUTE: return a.substitute > 0 || a.hp <= a.f.stats[0] / 4;
            case FOCUS_ENERGY: return a.focused;
            case ATTRACT: return d.inLove || a.gender * d.gender != 2;
            case NIGHTMARE: return d.nightmare || d.status != ASLEEP;
            case ENCORE: return d.encored >= 0;
            case DISABLE: return d.disabled >= 0;
            case SLEEP_TALK: return a.status != ASLEEP;
            case BELLY_DRUM: return 2 * a.hp <= a.f.stats[0] || a.stages[ATTACK] >= 6;
            default: return false;
        }
    }

    int[] options() {
        int[] found = new int[10];
        int n = 0;
        Now me = at.own[at.active];
        if (!at.replacing) {
            for (int pass = 0; pass < 2 && n == 0; pass++) for (int i = 0; i < me.f.moves.length; i++) {
                if (i == me.disabled || me.encored >= 0 && i != me.encored || me.f.moves[i][NUMBER] == 0 ||
                    me.pp != null && me.pp[i] <= 0 || pass == 0 && idle(me, at.foe[at.foeActive], me.f.moves[i])) continue;
                found[n++] = i;
            }
            if (n == 0) found[n++] = WAIT;
        }
        for (int i = 0; i < at.own.length; i++) {
            if (i != at.active && at.own[i].hp > 0 && (at.replacing || !at.held)) found[n++] = SWITCH + i;
        }
        return java.util.Arrays.copyOf(found, n);
    }

    private void set(Side s, Now now) {
        s.start(now.f);
        s.hp = now.hp;
        s.status = now.status;
        s.poison = Math.max(1, now.poison);
        if (s.status == ASLEEP) s.sleep = 1 + random(3);
        s.pp = now.pp == null ? null : now.pp.clone();
        System.arraycopy(now.stages, 0, s.stages, 0, 8);
        s.confused = now.confused ? 1 + random(4) : 0;
        s.charging = now.charging;
        s.locked = now.locked;
        s.lockFor = 1 + random(2);
        s.seeded = now.seeded;
        s.recharging = now.recharging;
        s.substitute = now.substitute;
        s.gender = now.gender;
        s.last = now.last;
        s.disabled = now.disabled;
        s.disabledFor = 1 + random(6);
        s.encored = now.encored;
        s.encoredFor = 1 + random(4);
        s.count = now.count;
        s.protects = now.protects;
        s.perish = now.perish;
        s.trapped = now.trapped ? 1 + random(4) : 0;
        s.cursed = now.cursed;
        s.nightmare = now.nightmare;
        s.inLove = now.inLove;
        s.focused = now.focused;
        s.curled = now.curled;
        s.aimedAt = now.aimedAt;
    }

    // A calculation nobody waits for any more ends here.
    private static void stop() {
        if (Thread.currentThread().isInterrupted()) throw new java.util.concurrent.CancellationException();
    }

    private void prepare(int game) { // as it stands
        live = true;
        seed(game + 1); // the same luck for every option
        size[0] = at.own.length;
        size[1] = at.foe.length;
        out[0] = at.active;
        out[1] = at.foeActive;
        for (Side[] side : sides) for (Side s : side) start(s, null);
        for (int i = 0; i < size[0]; i++) set(sides[0][i], at.own[i]);
        for (int i = 0; i < size[1]; i++) set(sides[1][i], at.foe[i]);
        int left = at.hidden.length;
        for (int i = 0, need = Math.min(at.hiddenCount, 6 - size[1]); i < left && need > 0; i++) {
            if (random(left - i) >= need) continue;
            sides[1][size[1]++].start(at.hidden[i]);
            need--;
        }
        for (int s = 0; s < 2; s++) {
            Side a = sides[s][out[s]];
            a.reflect = at.reflect[s];
            a.screen = at.screen[s];
            a.safeguard = at.safeguard[s];
            future[s] = at.future[s];
            futureDamage[s] = at.futureDamage[s];
            spikes[s] = at.spikes[s];
        }
        weather = at.weather;
        weatherFor = at.weatherFor;
        leaving = false;
        turns = 0;
    }

    @Override public void begin(int game, int option) {
        if ((game & 31) == 0) stop();
        prepare(game);
        if (at.replacing) {
            if (sides[1][out[1]].hp <= 0) another(); // both fell: who comes is not known to either side
            enter(0, option - SWITCH, at.passing);
            replace();
        } else {
            move(option);
        }
    }

    private void another() { // any one of the opponent's that still stands
        int n = 0, found = -1;
        for (int i = 0; i < size[1]; i++) if (sides[1][i].hp > 0 && random(++n) == 0) found = i;
        if (found >= 0) enter(1, found, false);
    }

    private int[] goingOn(Side a) { return a.charging != null ? a.charging : a.locked; }

    private void move(int option) {
        Side a = sides[0][out[0]], b = sides[1][out[1]];
        int[] theirs = goingOn(b) != null ? goingOn(b) : choose(b, a, .1);
        // Before Perish Song takes it, a Pokémon leaves. Otherwise nobody switches after the first turn.
        int change = option >= SWITCH ? option - SWITCH : turns > 0 && a.perish == 1 ? next(0) : -1;
        int away = turns > 0 && b.perish == 1 ? next(1) : -1;
        if (away >= 0) {
            enter(1, away, false);
            theirs = null;
        }
        boolean mineFirst;
        int[] mine = null;
        if (change >= 0) { // the opponent has chosen its move for the one that leaves
            if (theirs != null && theirs[EFFECT] == PURSUIT) {
                leaving = true;
                play(1, theirs, true);
                leaving = false;
                theirs = null;
            }
            enter(0, change, false);
            mineFirst = true;
        } else {
            a = sides[0][out[0]];
            b = sides[1][out[1]];
            mine = goingOn(a) != null ? goingOn(a) : option >= 0 ? a.f.moves[option] : choose(a, b, .02);
            int ahead = priority(mine) - priority(theirs);
            double fast = a.speed(), other = b.speed();
            if (a.f.item == QUICK_CLAW && random() < .23) fast = 1e6;
            if (b.f.item == QUICK_CLAW && random() < .23) other = 1e6;
            mineFirst = away < 0 && (ahead != 0 ? ahead > 0 : fast != other ? fast > other : random() < .5);
        }
        int s = mineFirst ? 0 : 1;
        play(s, s == 0 ? mine : theirs, true);
        if (standing()) after(s);
        if (standing()) {
            play(1 - s, s == 0 ? theirs : mine, false);
            if (standing()) after(1 - s);
        }
        finish();
        turns++;
        replace();
    }

    private boolean standing() { return sides[0][out[0]].hp > 0 && sides[1][out[1]].hp > 0; }

    private void replace() {
        for (int s = 0; s < 2; s++) {
            while (sides[s][out[s]].hp <= 0) { // (again, if the spikes take the next one)
                int i = next(s);
                if (i < 0) break;
                enter(s, i, false);
            }
        }
    }

    @Override public boolean over() { return left(0) <= 0 || left(1) <= 0 || turns >= LONGEST; }
    @Override public void turn() { move(WAIT); }

    // What is left of a team, 1 for all in full health
    private double left(int s) {
        double sum = 0;
        for (int i = 0; i < size[s]; i++) {
            Side x = sides[s][i];
            if (x.hp > 0) sum += (.3 + .7 * x.hp / x.f.stats[0]) * (x.status == 0 ? 1 : x.status == FROZEN || x.status == ASLEEP ? .6 : .85);
        }
        return sum / Math.max(1, size[s]);
    }

    // Winning is what counts. What is left tells close options apart, and a win that takes longer is worth a little less:
    // each further turn is one in which more can go wrong than is calculated here.
    @Override public double result() {
        double mine = left(0), theirs = left(1);
        return (mine > 0 && theirs <= 0 ? .8 - TURN * Math.min(turns, 20) : 0) + .1 * (1 + mine - theirs);
    }

    // ---- fights ----

    // How often a beats b, both alone
    double alone(Fighter a, Fighter b, int games) {
        int won = 0;
        for (Side[] side : sides) for (int i = 1; i < 3; i++) side[i].f = null;
        out[0] = out[1] = 0;
        Side x = sides[0][0], y = sides[1][0];
        for (int g = 0; g < games; g++) {
            x.start(a);
            y.start(b);
            for (int t = 0; t < 60 && x.hp > 0 && y.hp > 0; t++) turn(x, y);
            if (x.hp > 0 && y.hp <= 0) won++;
        }
        return won / (double) games;
    }

    // How well a stands against d as they are, for sending the next one in
    private double match(Side a, Side d) {
        double mine = 0, theirs = 0;
        for (int[] m : a.f.moves) mine = Math.max(mine, share(a, d, m));
        for (int[] m : d.f.moves) theirs = Math.max(theirs, share(d, a, m));
        return mine - theirs + (a.speed() > d.speed() ? .1 : 0);
    }

    private double share(Side a, Side d, int[] m) {
        return Math.min(1, damage(a, d, m, false) * hits(m[EFFECT]) / Math.max(1, d.hp)) * accuracy(a, d, m);
    }

    // The place of a's strongest move against d, -1 when none does anything
    int strongest(Fighter a, Fighter d) {
        Side x = sides[0][0], y = sides[1][0];
        x.start(a);
        y.start(d);
        int best = -1;
        double top = 0;
        for (int k = 0; k < a.moves.length; k++) {
            int[] m = a.moves[k];
            double now = damage(x, y, m, false) * hits(m[EFFECT]) * accuracy(x, y, m) *
                         (charges(m[EFFECT]) || m[EFFECT] == RECHARGE || m[EFFECT] == EXPLODE ? .5 : 1);
            if (now <= top) continue;
            top = now;
            best = k;
        }
        return best;
    }

    // One battle; the first of own begins. true: own wins
    private boolean battle(Fighter[] own, Fighter[] foe, int foeLead) {
        for (int i = 0; i < 3; i++) {
            start(sides[0][i], i < own.length ? own[i] : null);
            start(sides[1][i], i < foe.length ? foe[i] : null);
        }
        out[0] = 0;
        out[1] = foeLead;
        for (int t = 0; t < 150; t++) {
            turn(sides[0][out[0]], sides[1][out[1]]);
            boolean mine = alive(sides[0]), theirs = alive(sides[1]);
            if (!mine || !theirs) return mine;
            for (int s = 0; s < 2; s++) {
                if (sides[s][out[s]].hp > 0) continue;
                Side against = sides[1 - s][out[1 - s]];
                int best = -1;
                double top = 0;
                for (int i = 0; i < 3; i++) {
                    Side next = sides[s][i];
                    if (next.f == null || next.hp <= 0) continue;
                    double x = match(next, against);
                    if (best >= 0 && x <= top) continue;
                    best = i;
                    top = x;
                }
                out[s] = best;
                sides[s][best].enter();
            }
        }
        return false;
    }

    private static void start(Side side, Fighter f) {
        if (f != null) side.start(f);
        side.f = f;
        if (f == null) side.hp = 0;
    }

    private static boolean alive(Side[] side) { return side[0].hp > 0 || side[1].hp > 0 || side[2].hp > 0; }

    // The computer rates its possible threes against all six of the player's and takes one of the best (fragment80).
    Fighter[][] threes(Fighter[] foe, Fighter[] own, int cap) {
        int n = foe.length;
        if (n <= 3) return new Fighter[][] { foe };
        double[] good = new double[n];
        for (int i = 0; i < n; i++) {
            for (Fighter o : own) {
                sides[0][0].start(foe[i]);
                sides[1][0].start(o);
                good[i] += match(sides[0][0], sides[1][0]);
            }
        }
        Fighter[][] best = new Fighter[4][];
        double[] values = new double[4];
        int count = 0;
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) {
            if (cap > 0 && foe[a].level + foe[b].level + foe[c].level > cap) continue;
            double x = good[a] + good[b] + good[c];
            int at = count;
            while (at > 0 && values[at - 1] < x) at--;
            if (at == 4) continue;
            for (int k = Math.min(count, 3); k > at; k--) {
                best[k] = best[k - 1];
                values[k] = values[k - 1];
            }
            best[at] = new Fighter[] { foe[a], foe[b], foe[c] };
            values[at] = x;
            if (count < 4) count++;
        }
        return count == 0 ? new Fighter[][] { foe } : java.util.Arrays.copyOf(best, count);
    }

    // How often own wins, the first one leading
    double teams(Fighter[] own, Fighter[][] threes, int games) {
        int won = 0;
        for (int g = 0; g < games; g++) {
            Fighter[] foe = threes[g % threes.length];
            if (battle(own, foe, random(Math.min(3, foe.length)))) won++;
        }
        return won / (double) games;
    }

    // Which three to bring from own, the one to begin with first, null when no three are allowed. share[0]: how often they win
    int[] pick(Fighter[] own, Fighter[] foe, int cap, int games, double[] share) {
        int n = own.length;
        Fighter[][] threes = threes(foe, own, cap);
        int[] best = null;
        double top = -1;
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) {
            if (cap > 0 && own[a].level + own[b].level + own[c].level > cap) continue;
            for (int lead = 0; lead < 3; lead++) {
                int[] order = lead == 0 ? new int[] { a, b, c } : lead == 1 ? new int[] { b, a, c } : new int[] { c, a, b };
                Fighter[] team = { own[order[0]], own[order[1]], own[order[2]] };
                double x = teams(team, threes, games);
                if (x + .1 > top) x = (x + 3 * teams(team, threes, 3 * games)) / 4; // a closer look at the good ones
                if (x <= top) continue;
                top = x;
                best = order;
            }
        }
        if (share != null) share[0] = Math.max(0, top);
        return best;
    }
}
