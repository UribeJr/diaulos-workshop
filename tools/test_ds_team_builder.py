#!/usr/bin/env python3
"""Diaulos DS: checks the suggestions (TeamBuilder.java, Duel.java) with small made-up cups. Needs a JDK."""
import subprocess
import sys
import tempfile
from pathlib import Path

JAVA = Path(__file__).resolve().parents[1] / "android/app/src/main/java/io/github/exusxt/diaulosds"
SOURCES = [JAVA / "TeamBuilder.java", JAVA / "Duel.java", JAVA / "BattleAdvice.java"]

# Only what they ask of the real one, which needs Android's JSON classes
INDEX = """
package io.github.exusxt.diaulosds;
final class DexIndex {
    final int[][] chart = new int[17][17];
    int multiplier(int attack, int first, int second) {
        int result = chart[attack][first];
        return first == second ? result : result * chart[attack][second] / 10;
    }
}
"""

MAIN = """
package io.github.exusxt.diaulosds;
import java.util.Arrays;
final class TeamBuilderTest {
    static final int NORMAL = 0, GROUND = 4, ROCK = 5, GHOST = 7, STEEL = 8, FIRE = 9, WATER = 10, GRASS = 11, ELECTRIC = 12;
    static final int SLEEP = 1, EXPLODE = 7, FIRST = 0x67;
    static final DexIndex dex = new DexIndex();
    static int failed;
    static void check(String what, boolean ok) {
        if (!ok) { failed++; System.out.println("FAILED: " + what); }
    }
    static int[] move(int type, int power, int accuracy, int effect) {
        return new int[] { type, power, accuracy, type <= STEEL ? 1 : 0, effect, 0, 1 };
    }
    static int[] hit(int type) { return move(type, 80, 255, 0); }
    static Duel.Fighter mon(int species, int level, int type, int[]... moves) {
        Duel.Fighter m = new Duel.Fighter();
        m.species = species; m.level = level; m.type1 = m.type2 = type; m.moves = moves;
        m.stats = new int[] { 150, 100, 100, 100, 100, 100 };
        return m;
    }
    static Duel.Fighter[][] cup(int... types) { // one trainer per type
        Duel.Fighter[][] foes = new Duel.Fighter[types.length][6];
        for (int t = 0; t < types.length; t++) for (int i = 0; i < 6; i++) foes[t][i] = mon(100 + i, 50, types[t], hit(types[t]));
        return foes;
    }
    static boolean[] all(int n, int... without) {
        boolean[] allowed = new boolean[n];
        Arrays.fill(allowed, true);
        for (int i : without) allowed[i] = false;
        return allowed;
    }
    static TeamBuilder.Team build(Duel.Fighter[] mons, Duel.Fighter[][] foes, int cap, int... without) {
        return new TeamBuilder(dex, mons, foes, cap).build(all(mons.length, without));
    }
    static boolean has(TeamBuilder.Team t, int member) {
        for (int m : t.members) if (m == member) return true;
        return false;
    }
    static double duel(Duel.Fighter a, Duel.Fighter b) {
        Duel d = new Duel(dex);
        d.seed(1);
        return d.alone(a, b, 400);
    }
    public static void main(String[] args) {
        for (int[] row : dex.chart) Arrays.fill(row, 10);
        int[][] rows = { { WATER, FIRE, 20 }, { WATER, GROUND, 20 }, { WATER, WATER, 5 }, { WATER, GRASS, 5 },
            { FIRE, WATER, 5 }, { FIRE, FIRE, 5 }, { FIRE, GRASS, 20 }, { FIRE, STEEL, 20 }, { GRASS, WATER, 20 },
            { GRASS, GROUND, 20 }, { GRASS, FIRE, 5 }, { GRASS, GRASS, 5 }, { ELECTRIC, WATER, 20 },
            { ELECTRIC, GROUND, 0 }, { ELECTRIC, ELECTRIC, 5 }, { GROUND, FIRE, 20 }, { GROUND, ELECTRIC, 20 },
            { GROUND, GRASS, 5 }, { NORMAL, GHOST, 0 }, { NORMAL, ROCK, 5 }, { ROCK, FIRE, 20 }, { ROCK, GROUND, 5 } };
        for (int[] r : rows) dex.chart[r[0]][r[1]] = r[2];

        // Single fights
        Duel.Fighter plain = mon(1, 50, NORMAL, hit(NORMAL)), other = mon(2, 50, NORMAL, hit(NORMAL));
        check("equals", Math.abs(duel(plain, other) - .5) < .1);
        check("the better type", duel(mon(1, 50, WATER, hit(WATER)), mon(2, 50, FIRE, hit(FIRE))) > .95);
        check("immune", duel(plain, mon(2, 50, GHOST, hit(GHOST))) == 0);
        other.stats[3] = 101;
        check("the faster one", duel(plain, other) < .5);
        check("a first strike", duel(mon(1, 50, NORMAL, move(NORMAL, 80, 255, FIRST)), other) > .5);
        other.item = 0x92;
        check("Leftovers", duel(plain, other) < .4);
        check("Explosion does not win alone", duel(mon(1, 50, NORMAL, move(NORMAL, 250, 255, EXPLODE)), other) == 0);
        check("sleep helps", duel(mon(1, 50, NORMAL, hit(NORMAL), move(GRASS, 0, 255, SLEEP)), mon(2, 50, NORMAL, hit(NORMAL))) > .6);
        check("no moves", duel(mon(1, 50, NORMAL), plain) == 0);
        check("fixed damage", duel(mon(1, 50, NORMAL, move(NORMAL, -80, 255, 0)), plain) > .9);

        // Three of six, and who begins
        Duel.Fighter[] own = { mon(1, 50, GRASS, hit(GRASS)), mon(2, 50, FIRE, hit(FIRE)), mon(3, 50, WATER, hit(WATER)),
            mon(4, 50, ELECTRIC, hit(ELECTRIC)) };
        double[] share = new double[1];
        Duel.Fighter[] foe = cup(WATER)[0];
        for (Duel.Fighter f : foe) f.stats[0] = 240;
        int[] three = new Duel(dex).pick(own, foe, 0, 60, share);
        check("Fire stays behind", three.length == 3 && three[0] != 1 && three[1] != 1 && three[2] != 1);
        check("they win", share[0] > .5);
        check("a good one begins", three[0] == 0 || three[0] == 3);
        check("no legal three to pick", new Duel(dex).pick(own, cup(WATER)[0], 149, 10, null) == null);

        // One of each type with its own move, against a Fire, a Water and a Ground trainer
        Duel.Fighter[] types = new Duel.Fighter[17];
        for (int t = 0; t < 17; t++) types[t] = mon(t + 1, 50, t, hit(t));
        TeamBuilder.Team team = build(types, cup(FIRE, WATER, GROUND), 155);
        check("six members", team.members.length == 6);
        check("Water is in", has(team, WATER));
        check("Grass or Electric is in", has(team, GRASS) || has(team, ELECTRIC));
        for (double t : team.trainers) check("strong against all", t > TeamBuilder.STRONG);
        check("three used per trainer", Arrays.stream(team.uses).sum() == 9);
        check("the most used first", team.uses[0] >= team.uses[5]);
        check("its best move", team.bestMoves[0][0] == 0 && team.bestMoves[0][1] == -1);
        check("the same each time", Arrays.equals(team.members, build(types, cup(FIRE, WATER, GROUND), 155).members));
        check("left out on request", !has(build(types, cup(FIRE, WATER, GROUND), 155, WATER), WATER));

        // One of each species, and the better of two
        Duel.Fighter[] twice = Arrays.copyOf(types, 19);
        twice[17] = mon(WATER + 1, 50, WATER, move(WATER, 80, 20, 0));
        twice[18] = mon(WATER + 1, 50, WATER, hit(WATER));
        twice[18].stats[4] = 140;
        team = build(twice, cup(FIRE), 165);
        check("one of a species, not the weakest", !has(team, 17) && has(team, 18) != has(team, WATER));

        // Level totals
        Duel.Fighter[] levels = new Duel.Fighter[12];
        for (int i = 0; i < 12; i++) levels[i] = mon(i + 1, i < 6 ? 30 : 25, NORMAL, hit(NORMAL));
        team = build(levels, cup(NORMAL), 80);
        int light = 0;
        for (int m : team.members) if (levels[m].level == 25) light++;
        check("enough low levels", light >= 2);
        for (Duel.Fighter m : levels) m.level = 30;
        check("no legal three", build(levels, cup(NORMAL), 80) == null);
        check("no total, no limit", build(levels, cup(NORMAL), 0) != null);

        // The castle: opponents rise with the highest level
        Duel.Fighter raised = TeamBuilder.raised(new Duel.Fighter[][] { { plain } }, 100)[0][0];
        check("raised", raised.level == 100 && raised.stats[0] == 290 && raised.stats[1] == 195 && plain.level == 50);
        Duel.Fighter[] mixed = Arrays.copyOf(types, 17);
        mixed[NORMAL] = mon(1, 100, NORMAL, hit(NORMAL)); // no better for its level, but it lifts all opponents
        team = new TeamBuilder.Castle(dex, mixed, cup(FIRE, WATER)).build(all(17));
        check("a lone high level stays out", !has(team, NORMAL));

        // Few or useless candidates
        check("three are enough", build(Arrays.copyOf(types, 3), cup(FIRE), 0).members.length == 3);
        check("two are not", build(Arrays.copyOf(types, 2), cup(FIRE), 0) == null);
        check("no trainers", build(types, new Duel.Fighter[0][], 0) == null);
        Duel.Fighter[] harmless = { mon(1, 50, NORMAL), mon(2, 50, NORMAL), mon(3, 50, NORMAL) };
        team = build(harmless, cup(ROCK), 0);
        check("no damaging move", team.trainers[0] == 0 && team.bestMoves[0][0] == -1);
        System.out.println(failed == 0 ? "ok" : failed + " failed");
        System.exit(failed == 0 ? 0 : 1);
    }
}
"""


def main() -> int:
    with tempfile.TemporaryDirectory() as tmp:
        files = [Path(tmp) / "DexIndex.java", Path(tmp) / "TeamBuilderTest.java"]
        for path, text in zip(files, (INDEX, MAIN)):
            path.write_text(text, encoding="utf-8")
        subprocess.run(["javac", "-encoding", "UTF-8", "-d", tmp, *files, *SOURCES], check=True)
        return subprocess.run(["java", "-cp", tmp, "io.github.exusxt.diaulosds.TeamBuilderTest"]).returncode


if __name__ == "__main__":
    sys.exit(main())
