package io.github.exusxt.diaulosds;

import java.util.ArrayList;
import java.util.Comparator;
import java.util.Locale;

final class MoveChoices {
    final int id;
    final String name;
    MoveChoices(int id,String name) { this.id=id;this.name=name; }
    @Override public String toString() { return name; }
    static ArrayList<MoveChoices> search(String[] names,String query) {
        String q=key(query);
        ArrayList<MoveChoices> results=new ArrayList<>();
        for(int i=1;i<names.length;i++) {
            String n=names[i]==null ? "" : names[i].trim();
            if(!n.isEmpty() && key(n).contains(q)) results.add(new MoveChoices(i,n));
        }
        results.sort(Comparator.comparing((MoveChoices m)->m.name,String.CASE_INSENSITIVE_ORDER).thenComparingInt(m->m.id));
        if(key("None").contains(q)) results.add(0,new MoveChoices(0,"None"));
        return results;
    }
    private static String key(String s) {
        StringBuilder cleaned=new StringBuilder();
        java.text.Normalizer.normalize(s,java.text.Normalizer.Form.NFKD)
                .toLowerCase(Locale.ROOT).codePoints().filter(Character::isLetterOrDigit).forEach(cleaned::appendCodePoint);
        return cleaned.toString();
    }
}
