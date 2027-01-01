package io.github.exusxt.diaulosds;

// Only sending in another Pokémon (20 to 25) needs a second tap. Moves and the team's order stay immediate.
final class SwitchConfirmation {
    private int pending;
    private long deadline;

    void clear() { pending = 0; }

    boolean expire(long now) {
        if (pending == 0 || now < deadline) return false;
        clear();
        return true;
    }

    boolean armed(int action) { return pending != 0 && pending == action; }

    boolean accept(int action, long now) {
        expire(now);
        if (action >= 20 && action <= 25 && !armed(action)) {
            pending = action;
            deadline = now + 3000;
            return false;
        }
        clear();
        return action != 0;
    }
}
