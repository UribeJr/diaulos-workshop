package io.github.exusxt.diaulosds;

import java.text.Normalizer;
import java.util.Locale;
import java.util.TreeSet;
import org.json.JSONArray;
import org.json.JSONException;

// The Pokédex's data (the catalog function in panel.cpp), its search and the type arithmetic.
final class DexIndex {
    static final int COUNT = 251;

    static final class Entry {
        String name, search;
        int type1, type2;
        final int[] stats = new int[6]; // HP, Attack, Defense, Speed, Special Attack, Special Defense
    }

    final int version, types, options; // (options: PanelOptions)
    final Entry[] entries = new Entry[COUNT + 1];
    final int[] results = new int[COUNT];
    final String keys; // what the search page offers
    int count;
    private final int[][] chart;

    DexIndex(JSONArray root) throws JSONException {
        version = root.getInt(0);
        JSONArray list = root.getJSONArray(1), rows = root.getJSONArray(2);
        types = rows.length();
        options = root.optInt(3);
        chart = new int[types][types];
        for (int i = 0; i < types; i++) {
            for (int k = 0; k < types; k++) chart[i][k] = rows.getJSONArray(i).getInt(k);
        }
        TreeSet<Character> extra = new TreeSet<>();
        String plain = "1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ♀♂";
        for (int id = 1; id <= COUNT; id++) {
            JSONArray a = list.getJSONArray(id);
            Entry e = entries[id] = new Entry();
            e.name = a.getString(0);
            e.search = normalize(e.name);
            e.type1 = a.getInt(1);
            e.type2 = a.getInt(2);
            for (int k = 0; k < 6; k++) e.stats[k] = a.getJSONArray(3).getInt(k);
            for (char c : e.search.toCharArray()) if (plain.indexOf(c) < 0) extra.add(c);
        }
        StringBuilder all = new StringBuilder(extra.size() > 20 ? "1234567890" : plain);
        for (char c : extra) all.append(c);
        if (extra.size() > 20) all.append(plain.substring(10)); // (Japanese and Korean names: their own letters first)
        keys = all.toString();
        search("", null, 0);
    }

    // Accents and punctuation do not matter, Japanese voicing marks do.
    static String normalize(String text) {
        StringBuilder out = new StringBuilder();
        for (char c : text.toUpperCase(Locale.ROOT).toCharArray()) {
            if (c < 256) c = Normalizer.normalize(String.valueOf(c), Normalizer.Form.NFD).charAt(0);
            if (Character.isLetterOrDigit(c) || "♀♂ー".indexOf(c) >= 0) out.append(c);
        }
        return out.toString();
    }

    static String number(int id) { return String.format(Locale.ROOT, "%03d", id); }

    void search(String input, boolean[] only, int without) {
        String q = normalize(input);
        count = 0;
        for (int id = 1; id <= COUNT; id++) {
            if (id == without || (only != null && !only[id])) continue;
            if (number(id).startsWith(q) || Integer.toString(id).startsWith(q) || entries[id].search.contains(q)) {
                results[count++] = id;
            }
        }
    }

    // Times ten, rounded down as the game does
    int multiplier(int attack, int first, int second) {
        if (attack >= types || first >= types || second >= types) return 10;
        int result = chart[attack][first];
        return first == second ? result : result * chart[attack][second] / 10;
    }
}
