package io.github.exusxt.diaulosds;

// Type matchups for picking a team, independent of Android. Multipliers are times ten, as in DexIndex.
final class TeamHelper {
    static final class Matchup {
        int attack, defense, move = -1; // the best own move, the opponent's best own type, that move's index
        int verdict;                    // 1 strong, 0 even, -1 weak
    }

    // moves: the types of the moves whose damage follows their type
    static Matchup rate(DexIndex chart, int[] moves, int own1, int own2, int foe1, int foe2) {
        Matchup m = new Matchup();
        for (int i = 0; i < moves.length; i++) {
            int tenths = chart.multiplier(moves[i], foe1, foe2);
            if (m.move < 0 || tenths > m.attack) {
                m.attack = tenths;
                m.move = i;
            }
        }
        m.defense = Math.max(chart.multiplier(foe1, own1, own2), chart.multiplier(foe2, own1, own2));
        m.verdict = verdict(m.attack, m.defense);
        return m;
    }

    static int verdict(int attack, int defense) {
        return attack > 0 && attack >= 2 * defense ? 1 : defense > 0 && defense >= 2 * attack ? -1 : 0;
    }

    static final int FINE = 0, LOW_HP = 1, ASLEEP = 2, FROZEN = 3;

    // status: the snapshot's (1 asleep, 5 frozen)
    static int condition(int hp, int max, int status) {
        return status == 1 ? ASLEEP : status == 5 ? FROZEN : hp * 4 <= max ? LOW_HP : FINE;
    }

    // After a KO: the row to fight on with, the active one's own unless a reserve is a class better.
    // Classes: 1 strong, 0 even, -1 weak, -2 asleep, frozen or at a quarter of its HP or less
    static int advise(int[] attack, int[] defense, int[] hp, int[] max, int[] status, int active, boolean raised) {
        int best = -1, bestGrade = 0;
        double bestRatio = 0;
        for (int i = 0; i < attack.length; i++) {
            if (i == active || hp[i] <= 0) continue;
            int grade = grade(attack[i], defense[i], condition(hp[i], max[i], status[i]));
            double ratio = attack[i] / Math.max(1.25, defense[i]) + hp[i] / (double) Math.max(1, max[i]) / 1000;
            // Never into a bad matchup. Within a class the better ratio wins, then the fuller HP bar
            if (grade < 0 || (best >= 0 && (grade < bestGrade || (grade == bestGrade && ratio <= bestRatio)))) continue;
            best = i;
            bestGrade = grade;
            bestRatio = ratio;
        }
        int own = grade(attack[active], defense[active], condition(hp[active], max[active], status[active]));
        if (raised && own > -2) own++; // a switch would lose the raised stats
        return best >= 0 && bestGrade > own ? best : active;
    }

    private static int grade(int attack, int defense, int condition) {
        return condition != FINE ? -2 : verdict(attack, defense);
    }

    private TeamHelper() {}
}
