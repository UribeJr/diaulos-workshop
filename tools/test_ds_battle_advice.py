#!/usr/bin/env python3
"""Diaulos DS: checks the battle advice (BattleAdvice.java with Duel.java) in made-up situations. Needs a JDK."""
import subprocess
import sys
import tempfile
from pathlib import Path

from test_ds_team_builder import INDEX, SOURCES

MAIN = """
package io.github.exusxt.diaulosds;
import java.util.Arrays;
final class BattleAdviceTest {
    static final int NORMAL = 0, FLYING = 2, GROUND = 4, ROCK = 5, GHOST = 7, STEEL = 8, FIRE = 9, WATER = 10, GRASS = 11, ELECTRIC = 12, PSYCHIC = 13;
    static final int S = Duel.SWITCH;
    static final DexIndex dex = new DexIndex();
    static int failed;
    static int[] move(int number, int type, int power, int accuracy, int effect) {
        return new int[] { type, power, accuracy, type <= STEEL ? 1 : 0, effect, 0, number };
    }
    static final int[] SLAM = move(163, NORMAL, 70, 255, 0), SURF = move(57, WATER, 95, 255, 0), BOLT = move(85, ELECTRIC, 95, 255, 0),
        FLAME = move(53, FIRE, 95, 255, 0), LEAF = move(202, GRASS, 60, 255, 0), HYPER = move(63, NORMAL, 150, 230, 0x50),
        QUICK = move(98, NORMAL, 40, 255, 0x67), SPORE = move(147, GRASS, 0, 255, 0x01), BOOM = move(153, NORMAL, 250, 255, 0x07),
        DREAM = move(138, PSYCHIC, 100, 255, 0x08), RECOVER = move(105, NORMAL, 0, 255, 0x20), EDGE = move(38, NORMAL, 120, 255, 0x30),
        WEAK = move(33, NORMAL, 35, 242, 0), WAVE = move(86, ELECTRIC, 0, 255, 0x43), DIG = move(91, GROUND, 60, 255, 0x9B),
        TALK = move(214, NORMAL, 0, 255, 0x61), SUBSTITUTE = move(164, NORMAL, 0, 255, 0x4F),
        DANCE = move(14, NORMAL, 0, 255, 0x32), MIND = move(94, PSYCHIC, 90, 255, 0), ICE = move(58, WATER, 95, 255, 0),
        COUNTER = move(68, NORMAL, 1, 255, 0x59), COAT = move(243, PSYCHIC, 1, 255, 0x90);

    static Duel.Now mon(int species, int type, int speed, int[]... moves) {
        Duel.Now n = new Duel.Now();
        Duel.Fighter f = n.f = new Duel.Fighter();
        f.species = species; f.level = 50; f.type1 = f.type2 = type; f.moves = moves;
        f.stats = new int[] { 160, 100, 100, speed, 100, 100 };
        n.hp = 160;
        n.poison = 1;
        n.pp = new int[moves.length];
        Arrays.fill(n.pp, 10);
        return n;
    }
    static Duel.Position at(Duel.Now[] own, Duel.Now... foe) {
        Duel.Position p = new Duel.Position();
        p.own = own;
        p.foe = foe;
        for (Duel.Now n : foe) n.pp = null;
        return p;
    }
    static Duel.Now[] team(Duel.Now... own) { return own; }
    static BattleAdvice.Advice advice;
    static int find(Duel.Position p) {
        Duel d = new Duel(dex);
        d.position(p);
        advice = BattleAdvice.find(d, d.options(), S);
        return advice.best < 0 ? -2 : advice.options[advice.best];
    }
    static void is(String what, Duel.Position p, int... wanted) {
        int got = find(p);
        for (int w : wanted) if (w == got) return;
        failed++;
        System.out.println("FAILED: " + what + ": " + got + ", expected " + Arrays.toString(wanted) + " " + Arrays.toString(advice.options) + " " + Arrays.toString(advice.values));
    }
    static boolean offered(int option) {
        for (int o : advice.options) if (o == option) return true;
        return false;
    }
    static void check(String what, boolean ok) {
        if (!ok) { failed++; System.out.println("FAILED: " + what); }
    }

    public static void main(String[] args) {
        for (int[] row : dex.chart) Arrays.fill(row, 10);
        int[][] rows = { { FIRE, WATER, 5 }, { WATER, FIRE, 20 }, { FIRE, GRASS, 20 }, { GRASS, WATER, 20 }, { WATER, GRASS, 5 }, { GRASS, FIRE, 5 },
            { ELECTRIC, WATER, 20 }, { ELECTRIC, GROUND, 0 }, { ELECTRIC, GRASS, 5 }, { GROUND, ELECTRIC, 20 }, { GROUND, FIRE, 20 }, { NORMAL, GHOST, 0 },
            { FIRE, FIRE, 5 }, { WATER, WATER, 5 }, { GRASS, GRASS, 5 }, { ELECTRIC, ELECTRIC, 5 }, { WATER, GROUND, 20 }, { GRASS, GROUND, 20 }, { PSYCHIC, PSYCHIC, 5 } };
        for (int[] r : rows) dex.chart[r[0]][r[1]] = r[2];
        Duel.Position p;
        Duel.Now a, b, c;

        is("the strong type", at(team(mon(1, WATER, 100, SLAM, SURF)), mon(2, FIRE, 90, FLAME)), 1);
        is("no effect", at(team(mon(1, NORMAL, 100, SLAM, LEAF)), mon(2, GHOST, 90, WEAK)), 1);

        // A sure knockout beats a stronger move that misses or has to rest.
        b = mon(2, NORMAL, 110, SLAM); b.hp = 25;
        is("the sure knockout", at(team(mon(1, NORMAL, 120, HYPER, SLAM)), b, mon(3, NORMAL, 110, SLAM)), 1);
        a = mon(1, NORMAL, 50, SLAM, QUICK); a.hp = 20;
        b = mon(2, NORMAL, 100, SLAM); b.hp = 15;
        is("first strike", at(team(a), b), 1);

        // What cannot be chosen is never advised.
        a = mon(1, WATER, 100, SLAM, SURF); a.pp[1] = 0;
        is("out of PP", at(team(a), mon(2, FIRE, 90, FLAME)), 0);
        a = mon(1, WATER, 100, SLAM, SURF); a.disabled = 1;
        is("disabled", at(team(a), mon(2, FIRE, 90, FLAME)), 0);
        a = mon(1, WATER, 100, SLAM, SURF); a.encored = a.last = 0;
        is("Encore", at(team(a), mon(2, FIRE, 90, FLAME)), 0);
        check("Encore leaves one move", !offered(1));
        a = mon(1, NORMAL, 100, SLAM); a.pp[0] = 0;
        is("Struggle", at(team(a), mon(2, NORMAL, 90, SLAM)), Duel.WAIT);

        // Status
        is("put it to sleep", at(team(mon(1, NORMAL, 100, SLAM, SPORE)), mon(2, NORMAL, 90, SLAM)), 1);
        b = mon(2, NORMAL, 90, SLAM); b.status = Duel.ASLEEP;
        is("it sleeps already", at(team(mon(1, NORMAL, 100, SLAM, SPORE)), b), 0);
        is("Dream Eater", at(team(mon(1, PSYCHIC, 100, WEAK, DREAM)), b), 1);
        is("no Dream Eater when awake", at(team(mon(1, PSYCHIC, 100, WEAK, DREAM)), mon(2, NORMAL, 90, SLAM)), 0);
        b = mon(2, NORMAL, 90, SLAM); b.status = Duel.PARALYZED;
        is("paralyzed already", at(team(mon(1, NORMAL, 100, SLAM, WAVE)), b), 0);
        b = mon(2, NORMAL, 90, SLAM); b.substitute = 41;
        is("no status through a doll", at(team(mon(1, NORMAL, 100, SLAM, SPORE)), b), 0);
        a = mon(1, NORMAL, 100, SUBSTITUTE, SLAM); a.hp = 30;
        is("no doll without the HP", at(team(a), mon(2, NORMAL, 90, SLAM)), 1);
        a = mon(1, NORMAL, 100, SLAM, TALK); a.status = Duel.ASLEEP;
        is("Sleep Talk while asleep", at(team(a), mon(2, NORMAL, 90, WEAK)), 1);

        // Own health
        a = mon(1, NORMAL, 100, SLAM, RECOVER); a.hp = 20;
        is("heal", at(team(a), mon(2, NORMAL, 90, WEAK)), 1);
        a = mon(1, NORMAL, 100, EDGE, SLAM); a.hp = 5;
        b = mon(2, NORMAL, 90, SLAM); b.hp = 30;
        is("no recoil at the end", at(team(a), b), 1);
        b = mon(2, NORMAL, 90, SLAM); b.hp = 30;
        is("no explosion without need", at(team(mon(1, NORMAL, 100, BOOM, SLAM)), b), 1);

        // As good as won: nothing that only saves a little health or does nothing
        b = mon(2, NORMAL, 50, WEAK);
        for (int hp : new int[] { 160, 150, 140, 120 }) {
            a = mon(1, NORMAL, 120, SLAM, RECOVER); a.hp = hp;
            is("no healing with " + hp + " of 160 HP", at(team(a, mon(3, NORMAL, 100, SLAM)), b), 0);
        }
        b = mon(2, NORMAL, 50, WEAK); b.status = Duel.BURNED;
        is("no status move on one that has a status", at(team(mon(1, NORMAL, 120, SPORE, WAVE, SLAM)), b), 2);
        check("not even offered", !offered(0) && !offered(1));
        a = mon(1, NORMAL, 120, DANCE, SLAM); a.stages[1] = 6;
        is("no raising beyond the limit", at(team(a), b), 1);
        a = mon(1, PSYCHIC, 130, MIND, ICE, RECOVER); a.hp = 150;
        b = mon(2, PSYCHIC, 33, COUNTER, COAT);
        is("the stronger attack when it hardly matters", at(team(a, mon(3, NORMAL, 100, SLAM)), b), 1);

        // Every move wins just as surely: one of them, not silence (Mewtwo against Yanma in the Prime Cup)
        b = mon(2, FIRE, 50, WEAK); b.hp = 1;
        is("all the same", at(team(mon(1, WATER, 120, SLAM, SURF)), b), 0, 1);
        check("all the same is advice too", advice.values[0] == advice.values[1] && !advice.idle);
        a = mon(1, NORMAL, 100, SLAM, SURF); a.status = Duel.FROZEN;
        find(at(team(a), mon(2, NORMAL, 90, SLAM)));
        check("frozen: no move makes a difference", advice.idle);

        b = mon(2, NORMAL, 90, HYPER); b.recharging = true;
        is("a free turn", at(team(mon(1, NORMAL, 100, SLAM, SPORE)), b), 0, 1);

        // Switching
        b = mon(2, WATER, 110, SURF);
        is("stay in an even matchup", at(team(mon(1, WATER, 100, SLAM), mon(3, NORMAL, 100, SLAM)), b), 0);
        p = at(team(mon(1, FIRE, 90, FLAME), mon(3, ELECTRIC, 120, BOLT)), b);
        p.hidden = new Duel.Fighter[] { mon(5, GRASS, 95, LEAF, SLAM).f };
        p.hiddenCount = 1;
        is("out of a hopeless one", p, S + 1);
        p.held = true;
        is("not while held", p, 0);
        check("held: no switch is offered", !offered(S + 1));
        is("to the immune one", at(team(mon(1, WATER, 90, SURF), mon(3, GROUND, 120, DIG, SLAM)), mon(2, ELECTRIC, 110, BOLT)), S + 1);
        c = mon(3, ELECTRIC, 90, BOLT); c.hp = 20;
        is("not to one that falls at once", at(team(mon(1, NORMAL, 90, SLAM), c), b), 0);
        c = mon(3, ELECTRIC, 120, BOLT); c.hp = 0;
        is("never to a fainted one", at(team(mon(1, FIRE, 90, FLAME), c), b), 0);
        b = mon(2, WATER, 110, SURF); b.hp = 10;
        is("finish it first", at(team(mon(1, FIRE, 120, FLAME), mon(3, ELECTRIC, 120, BOLT)), b), 0);
        a = mon(1, NORMAL, 100, SLAM); a.hp = 0;
        p = at(team(a, mon(3, FIRE, 90, FLAME), mon(4, ELECTRIC, 120, BOLT)), mon(2, WATER, 110, SURF));
        p.replacing = true;
        is("who follows a fainted one", p, S + 2);
        // Both fell at once: judged by those the opponent may still have
        b = mon(2, NORMAL, 100, SLAM); b.hp = 0;
        p = at(team(a, mon(3, FIRE, 90, FLAME), mon(4, ELECTRIC, 120, BOLT)), b, mon(5, WATER, 110, SURF));
        p.replacing = true;
        is("both fell, a known one is left", p, S + 2);
        p = at(team(a, mon(3, FIRE, 90, FLAME), mon(4, ELECTRIC, 120, BOLT)), b);
        p.replacing = true;
        p.hidden = new Duel.Fighter[] { mon(5, WATER, 110, SURF).f, mon(6, WATER, 90, SURF).f };
        p.hiddenCount = 1;
        is("both fell, only hidden ones are left", p, S + 2);
        a = mon(1, NORMAL, 100, SLAM); a.perish = 1;
        is("away from Perish Song", at(team(a, mon(3, NORMAL, 100, SLAM)), mon(2, NORMAL, 90, SLAM), mon(6, NORMAL, 90, SLAM)), S + 1);

        // Opponents that were not out yet, and the same advice each time
        p = at(team(mon(1, WATER, 100, SLAM, SURF), mon(3, GRASS, 100, LEAF)), mon(2, FIRE, 90, FLAME));
        p.hidden = new Duel.Fighter[] { mon(4, GRASS, 90, LEAF).f, mon(5, ROCK, 50, SLAM).f, mon(6, FIRE, 90, FLAME).f };
        p.hiddenCount = 2;
        is("with hidden ones", p, 1);
        double[] once = advice.values;
        find(p);
        check("the same again", Arrays.equals(once, advice.values));
        if (failed == 0) System.out.println("ok");
        System.exit(failed);
    }
}
"""


def main():
    with tempfile.TemporaryDirectory() as tmp:
        index, test = Path(tmp) / "DexIndex.java", Path(tmp) / "BattleAdviceTest.java"
        index.write_text(INDEX, encoding="utf-8")
        test.write_text(MAIN, encoding="utf-8")
        subprocess.run(["javac", "-encoding", "UTF-8", "-d", tmp, index, test, *SOURCES], check=True)
        return subprocess.run(["java", "-cp", tmp, "io.github.exusxt.diaulosds.BattleAdviceTest"]).returncode


if __name__ == "__main__":
    sys.exit(main())
