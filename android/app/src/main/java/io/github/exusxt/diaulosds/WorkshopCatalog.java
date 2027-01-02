package io.github.exusxt.diaulosds;

import android.content.Context;
import android.content.SharedPreferences;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

// A neutral stock reference, generated from the existing Gen II save editor's data.
// Active Stadium rules remain authoritative on load. No ROM or game state is bundled.
final class WorkshopCatalog {
    final DexIndex dex;
    final String[] moves, items;
    private final JSONArray metadata, learn;
    private final SharedPreferences prefs;

    WorkshopCatalog(Context context) throws Exception {
        JSONObject root;
        try(InputStream in=context.getAssets().open("workshop_catalog.json")){
            java.io.ByteArrayOutputStream out=new java.io.ByteArrayOutputStream();
            byte[] buf=new byte[8192]; int n;
            while((n=in.read(buf))!=-1)out.write(buf,0,n);
            root=new JSONObject(new String(out.toByteArray(),StandardCharsets.UTF_8));
        }
        dex=new DexIndex(root.getJSONArray("dex"));
        moves=names(root.getJSONArray("moves")); items=names(root.getJSONArray("items"));
        metadata=root.getJSONArray("meta"); learn=root.getJSONArray("learn");
        prefs=context.getSharedPreferences("workshop_reference_v2",Context.MODE_PRIVATE);
        for(int i=1;i<items.length;i++) if(items[i].isEmpty()) items[i]=prefs.getString("item_"+i,"");
    }
    static String[] names(JSONArray a) {
        String[] s=new String[a.length()];for(int i=0;i<s.length;i++)s[i]=a.optString(i);return s;
    }
    void rememberItems(String[] observed) {
        SharedPreferences.Editor edit=prefs.edit();
        for(int i=1;i<Math.min(items.length,observed.length);i++)
            if(!observed[i].trim().isEmpty()&&items[i].isEmpty()){items[i]=observed[i];edit.putString("item_"+i,observed[i]);}
        edit.apply();
    }
    int meta(int move,int field) {
        JSONArray m=metadata.optJSONArray(move);return m==null?0:m.optInt(field);
    }
    int learnLevel(int species,int move) {
        JSONArray a=learn.optJSONArray(species); if(a==null)return 0;
        for(int i=0;i<a.length();i++){JSONArray pair=a.optJSONArray(i);if(pair!=null&&pair.optInt(1)==move)return pair.optInt(0);}
        return 0;
    }
    int[] starting(int species,int level) {
        int[] r=new int[4];JSONArray a=learn.optJSONArray(species);
        if(a==null)return r;
        java.util.ArrayList<Integer> found=new java.util.ArrayList<>();
        for(int i=0;i<a.length();i++){
            JSONArray pair=a.optJSONArray(i);
            if(pair!=null&&pair.optInt(0)<=level){
                Integer move=pair.optInt(1);found.remove(move);found.add(move);
            }
        }
        for(int i=0;i<Math.min(4,found.size());i++)r[i]=found.get(Math.max(0,found.size()-4)+i);
        return r;
    }
}
