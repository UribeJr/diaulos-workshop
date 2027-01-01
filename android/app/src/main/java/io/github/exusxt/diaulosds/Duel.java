package io.github.exusxt.diaulosds;

// A battle calculation for the suggestions, independent of Android: single Pokémon or teams fight each other many times
// with their real stats, moves, types and items, and both sides choose sensible moves. It leaves out what hardly ever
// decides a battle (PP, weather, Substitute, trapping, stealing, copied moves), so it is an estimate.
final class Duel {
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
    private static final int KARATE_CHOP = 2, RAZOR_WIND_MOVE = 13, RAZOR_LEAF = 75, CRABHAMMER = 152, REST = 156, SLASH = 163,
        AEROBLAST = 177, CROSS_CHOP = 238;
    private static final int FIGHTING = 1, FLYING = 2, POISON_TYPE = 3, GROUND = 4, ROCK = 5, BUG = 6, GHOST = 7, STEEL = 8,
        FIRE = 9, WATER = 10, GRASS = 11, ELECTRIC = 12, PSYCHIC = 13, ICE = 14, DRAGON = 15, DARK = 16;

    // Status: 0 none. TOXIC_POISON gets worse each turn
    private static final int POISONED = 1, TOXIC_POISON = 2, BURNED = 3, FROZEN = 4, PARALYZED = 5, ASLEEP = 6;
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

    private static final class Side {
        Fighter f;
        int hp, status, sleep, poison, confused, reflect, screen;
        int[] charging; // the move that comes next turn
        final int[] stages = new int[8];
        boolean seeded, recharging, flinched, bond, used; // used: the berry
        boolean rested;

        void start(Fighter fighter) {
            f = fighter;
            hp = f.stats[0];
            status = sleep = 0;
            used = rested = false;
            enter();
        }

        void enter() {
            for (int i = 0; i < stages.length; i++) stages[i] = 0;
            confused = reflect = screen = 0;
            charging = null;
            seeded = recharging = flinched = bond = false;
            if (status == TOXIC_POISON) poison = 1;
        }

        double speed() { return f.stats[SPEED] * stage(stages[SPEED]) * (status == PARALYZED ? .25 : 1); }
        boolean is(int type) { return f.type1 == type || f.type2 == type; }
        void hurt(double damage) { hp -= Math.max(1, (int) damage); }
        void heal(double gain) { hp = Math.min(f.stats[0], hp + (int) gain); }
        void raise(int stat, int by) { stages[stat] = Math.max(-6, Math.min(6, stages[stat] + by)); }
    }

    private final DexIndex dex;
    private final Side[][] sides = new Side[2][3];
    private final int[] out = new int[2];
    private long seed = 1;

    Duel(DexIndex dex) {
        this.dex = dex;
        for (Side[] side : sides) for (int i = 0; i < 3; i++) side[i] = new Side();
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

    private static int power(Side a, int[] m) {
        switch (m[EFFECT]) {
            case MAGNITUDE: return 71;
            case PRESENT: return 40;
            case ROLLOUT: return 2 * m[POWER]; // (it grows)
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
        double types = effectiveness(m[TYPE], d);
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
        return result * (a.is(m[TYPE]) ? 1.5 : 1) * types;
    }

    private static double accuracy(Side a, Side d, int[] m) {
        if (m[EFFECT] == KNOCK_OUT) return a.f.level < d.f.level ? 0 : .3;
        if (m[EFFECT] == NEVER_MISSES || m[ACCURACY] == 0) return 1;
        double result = m[ACCURACY] / 255.0 * aim(a.stages[AIM]) * aim(-d.stages[EVASION]);
        return Math.max(0, Math.min(1, d.f.item == BRIGHT_POWDER ? result - .08 : result));
    }

    private boolean canGet(Side d, int status, int type) {
        if (d.status != 0) return false;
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
        if (d.confused > 0) return;
        if (!d.used && (d.f.item == BITTER_BERRY || d.f.item == MIRACLE_BERRY)) d.used = true;
        else d.confused = 2 + random(4);
    }

    // ---- choosing ----

    // How good a move looks now: the share of the target's HP, more for a win, and what a status move is worth
    private double worth(Side a, Side d, int[] m) {
        int effect = m[EFFECT];
        double sure = accuracy(a, d, m), health = a.hp / (double) a.f.stats[0];
        if (effect == KNOCK_OUT) return effectiveness(m[TYPE], d) > 0 ? .9 * sure : 0;
        double expected = damage(a, d, m, false) * (fixed(m) ? 1 : .925) * hits(effect);
        if (expected > 0) {
            double share = Math.min(1, expected / Math.max(1, d.hp)), result = share * sure;
            if (share >= 1) result += sure * (effect == FIRST ? .8 : .5);
            else if (charges(effect) || effect == RECHARGE) result *= .55;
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
            case CURSE: return !a.is(GHOST) && health > .7 && a.stages[ATTACK] < 2 ? .25 : 0;
            case BELLY_DRUM: return health > .9 ? .35 : 0;
            default: return .02;
        }
    }

    private int[] choose(Side a, Side d, double chance) {
        int[] best = null;
        double top = -2;
        for (int[] m : a.f.moves) {
            double x = worth(a, d, m) + chance * random();
            if (x <= top) continue;
            top = x;
            best = m;
        }
        return best;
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
        for (int i = 0; i < times; i++) {
            double x = fixed(m) ? damage(a, d, m, false)
                                : damage(a, d, m, random() < critical) * (217 + random(39)) / 255;
            total += effect == TRIPLE_KICK ? x * (i + 1) : x;
        }
        int before = d.hp;
        d.hurt(total);
        if (d.hp <= 0 && d.f.item == FOCUS_BAND && random() < .12) d.hp = 1;
        total = Math.min(before, total);
        if (effect == DRAIN || effect == DREAM_EATER) a.heal(total / 2);
        if (effect == RECOIL) a.hurt(total / 4);
        if (effect == RECHARGE) a.recharging = true;
        if (effect == RAMPAGE && random() < .33) confuse(a);
        if (d.hp <= 0) {
            if (d.bond) a.hp = 0;
            return;
        }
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
