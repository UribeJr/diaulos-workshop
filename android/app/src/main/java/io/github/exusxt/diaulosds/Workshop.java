package io.github.exusxt.diaulosds;

import android.app.AlertDialog;
import android.content.Context;
import android.content.SharedPreferences;
import android.text.InputFilter;
import android.text.InputType;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.WindowManager;
import android.widget.ListView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Spinner;
import android.widget.TextView;
import android.widget.Toast;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Locale;
import org.json.JSONArray;
import org.json.JSONObject;

// Workshop is independent of the N64 save and any GB battery save.
final class Workshop {
    static final int SLOTS=6, FIELDS=24, LIMIT=40;
    private final Context context;
    private final SharedPreferences prefs;
    private final DexIndex dex;
    private final String[] moves;
    private final int[][] defaults;
    private final int low,high;
    private final Loader loader;
    interface Loader { void load(int[] team); }
    private final int[] itemIds;
    private final String[] itemNames;
    private static final class Team {
        String name;
        int[][] mons=new int[SLOTS][FIELDS];
        Team(String name){this.name=name;}
    }
    private ArrayList<Team> teams=new ArrayList<>();
    Workshop(Context context,DexIndex dex,String[] moves,String[] items,int[][] defaults,int low,int high,Loader loader){
        this.context=new android.view.ContextThemeWrapper(context,com.teamhippodrome.diaulos.R.style.WorkshopDialogTheme);this.dex=dex;this.moves=moves;this.defaults=defaults;
        this.low=low;this.high=high;this.loader=loader;
        ArrayList<Integer> ids=new ArrayList<>();ArrayList<String> labels=new ArrayList<>();
        ids.add(0);labels.add("None");
        for(int i=1;i<items.length;i++)if(!items[i].trim().isEmpty()){ids.add(i);labels.add(items[i]);}
        itemIds=new int[ids.size()];for(int i=0;i<ids.size();i++)itemIds[i]=ids.get(i);
        itemNames=labels.toArray(new String[0]);
        prefs=context.getSharedPreferences("workshop_teams_v1",Context.MODE_PRIVATE);
        try{
            JSONArray root=new JSONArray(prefs.getString("teams","[]"));
            for(int t=0;t<Math.min(root.length(),LIMIT);t++){
                JSONObject o=root.getJSONObject(t);Team team=new Team(o.getString("name"));
                JSONArray rows=o.getJSONArray("mons");
                for(int i=0;i<SLOTS;i++){
                    JSONArray row=rows.getJSONArray(i);
                    if(row.length()!=FIELDS)throw new IllegalArgumentException("Invalid team");
                    for(int j=0;j<FIELDS;j++)team.mons[i][j]=row.getInt(j);
                    if(team.mons[i][0]<0||team.mons[i][0]>251)throw new IllegalArgumentException("Invalid species");
                }
                teams.add(team);
            }
        }catch(Exception e){
            Toast.makeText(context,"Could not read Workshop library; original data retained",Toast.LENGTH_LONG).show();
            teams=null;
        }
    }
    private boolean save(){
        try{
            JSONArray root=new JSONArray();
            for(Team t:teams){
                JSONArray rows=new JSONArray();
                for(int[] m:t.mons){JSONArray row=new JSONArray();for(int v:m)row.put(v);rows.put(row);}
                root.put(new JSONObject().put("name",t.name).put("mons",rows));
            }
            return prefs.edit().putString("teams",root.toString()).commit();
        }catch(Exception e){return false;}
    }
    private void message(String text){Toast.makeText(context,text,Toast.LENGTH_LONG).show();}
    void open(){
        if(teams==null)return;
        String[] names=new String[teams.size()+1];
        names[0]="+ New team";
        for(int i=0;i<teams.size();i++)names[i+1]=teams.get(i).name;
        new AlertDialog.Builder(context).setTitle("Pokémon Workshop").setItems(names,(d,w)->{
            if(w==0){
                if(teams.size()>=LIMIT){message("Library is full");return;}
                Team t=new Team("New team");teams.add(t);edit(t);
            }else edit(teams.get(w-1));
        }).setNegativeButton("Close",null).show();
    }
    private int dp(int n){return Math.round(n*context.getResources().getDisplayMetrics().density);}
    private LinearLayout column(){LinearLayout l=new LinearLayout(context);l.setOrientation(LinearLayout.VERTICAL);l.setPadding(dp(18),dp(8),dp(18),dp(12));return l;}
    private void section(LinearLayout l,String text){
        TextView t=new TextView(context);
        t.setText(text);t.setTextColor(0xfff9c565);t.setTextSize(18);
        t.setTypeface(android.graphics.Typeface.create("sans-serif-medium",0));
        t.setPadding(0,dp(16),0,dp(6));l.addView(t);
    }
    private ScrollView scroll(LinearLayout l){ScrollView v=new ScrollView(context);v.addView(l);return v;}
    private void label(LinearLayout l,String text){TextView t=new TextView(context);t.setText(text);t.setTextSize(14);t.setTextColor(0xffd5deea);t.setPadding(0,dp(10),0,dp(4));l.addView(t);}
    private Button button(LinearLayout l,String text,Runnable action){Button b=new Button(context);b.setText(text);b.setAllCaps(false);b.setTextSize(15);b.setMinHeight(dp(44));
        b.setOnClickListener(v->action.run());l.addView(b);return b;}
    private EditText input(LinearLayout l,String name,String value,boolean number,int max){
        label(l,name);EditText e=new EditText(context);e.setSingleLine();e.setInputType(number?InputType.TYPE_CLASS_NUMBER:InputType.TYPE_CLASS_TEXT);e.setFilters(new InputFilter[]{new InputFilter.LengthFilter(max)});e.setText(value);l.addView(e);return e;
    }
    private Spinner spinner(LinearLayout l,String name,String[] options,int selected){
        label(l,name);Spinner v=new Spinner(context,Spinner.MODE_DIALOG);
        ArrayAdapter<String> adapter=new ArrayAdapter<>(context,android.R.layout.simple_spinner_item,options);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);v.setAdapter(adapter);
        v.setSelection(Math.max(0,Math.min(options.length-1,selected)));l.addView(v);return v;
    }
    private void movePicker(LinearLayout parent,int slot,int[] selected){
        label(parent,"Move "+(slot+1));
        Button trigger=button(parent,moveName(selected[slot]),()->{});
        trigger.setAllCaps(false);
        trigger.setOnClickListener(view->{
            LinearLayout l=column();
            EditText search=new EditText(context);
            search.setSingleLine(true);
            search.setHint("Search moves…");
            search.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
            l.addView(search);
            ListView list=new ListView(context);
            int available=context.getResources().getDisplayMetrics().heightPixels;
            int dp=Math.round(260*context.getResources().getDisplayMetrics().density);
            l.addView(list,new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT,Math.min(dp,available/2)));
            ArrayAdapter<MoveChoices> adapter=new ArrayAdapter<>(context,android.R.layout.simple_list_item_1);
            list.setAdapter(adapter);
            Runnable refresh=()->{
                adapter.clear();
                adapter.addAll(MoveChoices.search(moves,search.getText().toString()));
                adapter.notifyDataSetChanged();
                list.setSelection(0);
            };
            search.addTextChangedListener(new TextWatcher(){
                public void beforeTextChanged(CharSequence s,int start,int count,int after){}
                public void onTextChanged(CharSequence s,int start,int before,int count){refresh.run();}
                public void afterTextChanged(Editable e){}
            });
            AlertDialog dialog=new AlertDialog.Builder(context).setTitle("Choose move "+(slot+1))
                    .setView(l).setNegativeButton("Cancel",null).create();
            list.setOnItemClickListener((p,row,index,id)->{
                MoveChoices move=adapter.getItem(index);
                if(move==null)return;
                selected[slot]=move.id;
                trigger.setText(moveName(move.id));
                dialog.dismiss();
            });
            refresh.run();
            // Browse without summoning the keyboard; tap the field to filter immediately.
            search.clearFocus();
            dialog.setOnShowListener(d->{
                if(dialog.getWindow()!=null)dialog.getWindow().setSoftInputMode(
                        WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN|WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
            });
            dialog.show();
        });
    }

    private String moveName(int id){return id>0&&id<moves.length?moves[id]:"None";}
    private void edit(Team team){
        LinearLayout l=column();EditText name=input(l,"Team name",team.name,false,40);
        label(l,"Choose up to six Pokémon. Saved builds are independent of your Game Boy cartridges.");
        AlertDialog a=new AlertDialog.Builder(context).setTitle("Your team").setView(scroll(l)).setPositiveButton("Save",null).setNeutralButton("Load into cup",null).setNegativeButton("Library",null).create();
        Runnable saveName=()->{String n=name.getText().toString().trim();team.name=n.isEmpty()?"Untitled team":n;};
        for(int i=0;i<SLOTS;i++){
            final int slot=i;int[] v=team.mons[i];
            button(l,(i+1)+". "+(v[0]==0?"Add Pokémon":dex.entries[v[0]].name+" · Lv. "+v[1]),()->{saveName.run();a.dismiss();species(team,slot);});
            if(v[0]!=0)button(l,"Remove slot "+(i+1),()->{saveName.run();team.mons[slot]=new int[FIELDS];save();a.dismiss();edit(team);});
        }
        button(l,"Delete team",()->new AlertDialog.Builder(context).setTitle("Delete "+team.name+"?").setPositiveButton("Delete",(d,w)->{teams.remove(team);save();a.dismiss();open();}).setNegativeButton("Cancel",null).show());
        a.setOnShowListener(v->{
            a.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(b->{saveName.run();if(save()){a.dismiss();open();}else message("Could not save team");});
            a.getButton(AlertDialog.BUTTON_NEGATIVE).setOnClickListener(b->{saveName.run();save();a.dismiss();open();});
            a.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(b->{
                saveName.run();if(!save()){message("Could not save team");return;}
                int[] flat=new int[SLOTS*FIELDS];boolean any=false;
                for(int i=0;i<SLOTS;i++){System.arraycopy(team.mons[i],0,flat,i*FIELDS,FIELDS);any|=team.mons[i][0]!=0;}
                if(!any){message("Add a Pokémon first");return;}
                a.dismiss();loader.load(flat);
            });
        });a.show();
    }
    private void species(Team t,int slot){
        String[] names=new String[DexIndex.COUNT];
        for(int i=1;i<=DexIndex.COUNT;i++)names[i-1]=DexIndex.number(i)+"  "+dex.entries[i].name;
        int existing=t.mons[slot][0];
        if(existing!=0){new AlertDialog.Builder(context).setTitle(dex.entries[existing].name).setItems(new String[]{"Edit build","Change species"},(d,w)->{if(w==0)mon(t,slot,existing);else pickSpecies(t,slot,names);}).setNegativeButton("Back",(d,w)->edit(t)).show();}
        else pickSpecies(t,slot,names);
    }
    private void pickSpecies(Team t,int slot,String[] names){
        new AlertDialog.Builder(context).setTitle("Choose species").setItems(names,(d,w)->mon(t,slot,w+1)).setNegativeButton("Back",(d,w)->edit(t)).show();
    }
    private void mon(Team t,int slot,int species){
        int[] old=t.mons[slot];int[] v=old[0]==species?old.clone():new int[FIELDS];
        if(old[0]!=species){
            v[0]=species;v[1]=WorkshopDefaults.level(low,high);WorkshopDefaults.training(v,false);
            if(defaults[species]!=null){for(int i=0;i<4;i++)v[3+i]=defaults[species][i];}
        }
        LinearLayout l=column();
        section(l,"Pokémon");
        label(l,"Current cup level range: "+low+"–"+high+". The game checks species, move and item eligibility when loaded.");
        StringBuilder nick=new StringBuilder();for(int i=14;i<FIELDS&&v[i]!=0;i++)nick.append((char)v[i]);
        EditText nickname=input(l,"Nickname (optional, English uppercase)",nick.toString(),false,10);
        EditText level=input(l,"Level (1–100)",""+v[1],true,3);
        section(l,"Moves");
        int[] selectedMoves=Arrays.copyOfRange(v,3,7);
        for(int i=0;i<4;i++)movePicker(l,i,selectedMoves);
        int item=0;for(int i=0;i<itemIds.length;i++)if(itemIds[i]==v[2])item=i;
        if(v[2]!=0&&item==0)label(l,"This saved item is unavailable in the current cup; select a replacement.");
        Spinner held=spinner(l,"Held item",itemNames,item);
        section(l,"Training & stats");
        label(l,"New builds start with ordinary DVs and no bonus Stat Exp. Set the level to match your adventure team; species and level determine the base stats.");
        Button natural=button(l,"Natural training (default)",()->{});
        Button perfect=button(l,"Perfect training (optional)",()->{});
        String[] dvNames={"Attack DV (0–15)","Defense DV (0–15)","Speed DV (0–15)","Special DV (0–15)"};
        EditText[] dvs=new EditText[4];for(int i=0;i<4;i++)dvs[i]=input(l,dvNames[i],""+((v[7]>>(12-i*4))&15),true,2);
        button(l,"Make shiny (Gen 2 DVs)",()->{dvs[0].setText("15");for(int i=1;i<4;i++)dvs[i].setText("10");});
        String[] expNames={"HP Stat Exp","Attack Stat Exp","Defense Stat Exp","Speed Stat Exp","Special Stat Exp"};
        EditText[] exp=new EditText[5];for(int i=0;i<5;i++)exp[i]=input(l,expNames[i],""+v[8+i],true,5);
        EditText happy=input(l,"Friendship (0–255)",""+v[13],true,3);
        java.util.function.Consumer<Boolean> training=maxed->{
            int[] preset=new int[FIELDS];
            WorkshopDefaults.training(preset,maxed);
            for(int i=0;i<4;i++)dvs[i].setText(""+WorkshopDefaults.dv(preset[7],i));
            for(int i=0;i<5;i++)exp[i].setText(""+preset[8+i]);
            happy.setText(""+preset[13]);
        };
        natural.setOnClickListener(view->training.accept(false));
        perfect.setOnClickListener(view->training.accept(true));
        AlertDialog a=new AlertDialog.Builder(context).setTitle(dex.entries[species].name+" • Workshop").setView(scroll(l)).setPositiveButton("Save Pokémon",null).setNegativeButton("Back",(d,w)->edit(t)).create();
        a.setOnShowListener(a0->a.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(b->{
            try{
                int[] next=v.clone();next[1]=num(level,1,100);next[2]=itemIds[held.getSelectedItemPosition()];
                for(int i=0;i<4;i++){next[3+i]=selectedMoves[i];for(int j=0;j<i;j++)if(next[3+i]!=0&&next[3+i]==next[3+j])throw new IllegalArgumentException("Moves must be unique");}
                if(next[3]==0)throw new IllegalArgumentException("Select at least one move in slot 1");
                next[7]=0;for(int i=0;i<4;i++)next[7]=(next[7]<<4)|num(dvs[i],0,15);
                for(int i=0;i<5;i++)next[8+i]=num(exp[i],0,65535);next[13]=num(happy,0,255);
                String n=nickname.getText().toString().trim().toUpperCase(Locale.ROOT);
                if(!n.matches("[A-Z0-9 .!?'-]{0,10}"))throw new IllegalArgumentException("Use up to 10 English characters");
                Arrays.fill(next,14,FIELDS,0);for(int i=0;i<n.length();i++)next[14+i]=n.charAt(i);
                t.mons[slot]=next;if(!save())throw new IllegalArgumentException("Could not save");
                a.dismiss();edit(t);
            }catch(Exception e){message(e.getMessage()==null?"Check the values":e.getMessage());}
        }));a.show();
    }
    private static int num(EditText e,int min,int max){
        int n=Integer.parseInt(e.getText().toString());
        if(n<min||n>max)throw new IllegalArgumentException("Enter a value between "+min+" and "+max);return n;
    }
}
