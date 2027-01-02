package io.github.exusxt.diaulosds;

import android.app.AlertDialog;
import android.app.Dialog;
import android.content.Context;
import android.content.SharedPreferences;
import android.content.res.ColorStateList;
import android.graphics.Bitmap;
import android.graphics.Typeface;
import android.graphics.drawable.BitmapDrawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.text.InputFilter;
import android.text.InputType;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.*;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Locale;
import org.json.JSONArray;
import org.json.JSONObject;

// A single, full-screen, game-style Workshop with a persistent library shared by the launcher and Stadium.
final class Workshop {
    static final int SLOTS=6, FIELDS=24, LIMIT=40;
    // Stadium Club: paper, ink, cobalt and vermilion. Shared visual language with the native launcher.
    private static final int BG=0xfff0ead9, PANEL=0xfffffbef, CARD=0xfffffdf5,
        BORDER=0xffaab4b0, GOLD=0xff9c472f, TEXT=0xff192c42, MUTED=0xff526678,
        TEAL=0xff176a66, RED=0xffb63a3b, INK=0xff192c42, BLUE=0xff224a83,
        ACCENT=0xffea6548, WHITE=0xfffffbef;
    private final Typeface pixel;
    private final Context context;
    private final SharedPreferences prefs;
    private final DexIndex dex;
    private final WorkshopCatalog catalog;
    private final WorkshopArt art;
    private final String[] moves, items;
    private final int[][] defaults;
    private final int low,high,unique,cap;
    private final Loader loader;
    interface Loader { void load(int[] team); }
    private static final class Team {
        String name;
        int[][] mons=new int[SLOTS][FIELDS];
        Team(String name){this.name=name;}
    }
    private ArrayList<Team> teams=new ArrayList<>();
    private String loadedJson;
    private GameDialog screen;
    private Runnable back=()->{};
    private LinearLayout root, body;
    private int selected;
    private boolean coverage;
    private static Workshop active;

    static void standalone(Context context,String romPath) {
        try {
            WorkshopCatalog catalog=new WorkshopCatalog(context);
            new Workshop(context,catalog.dex,catalog.moves,catalog.items,new int[252][],1,100,-1,0,null,catalog,romPath).open();
        } catch(Exception e) {
            Toast.makeText(context,"Could not open Workshop catalog",Toast.LENGTH_LONG).show();
            android.util.Log.e("DiaulosWorkshop","Standalone catalog",e);
        }
    }
    Workshop(Context context,DexIndex dex,String[] moves,String[] items,int[][] defaults,int low,int high,int unique,int cap,Loader loader,WorkshopCatalog catalog,String romPath){
        this.context=new android.view.ContextThemeWrapper(context,com.teamhippodrome.diaulos.R.style.WorkshopDialogTheme);
        Typeface font;try{font=Typeface.createFromAsset(context.getAssets(),"fonts/Silkscreen-Regular.ttf");}catch(Exception e){font=Typeface.MONOSPACE;}
        pixel=font;
        this.dex=dex;this.moves=moves;this.items=items;this.defaults=defaults;this.low=low;this.high=high;this.unique=unique;this.cap=cap;this.loader=loader;this.catalog=catalog;
        art=new WorkshopArt(context,loader!=null,romPath);
        if(loader!=null)catalog.rememberItems(items);
        prefs=context.getSharedPreferences("workshop_teams_v1",Context.MODE_PRIVATE);
        loadedJson=prefs.getString("teams","[]");
        try{
            JSONArray root=new JSONArray(loadedJson);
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
        }catch(Exception e){message("Could not read Workshop library; original data retained");teams=null;}
    }
    private boolean save(){
        try{
            // Two screens share one library; never overwrite a newer snapshot from another editor.
            if(!loadedJson.equals(prefs.getString("teams","[]"))){message("Library changed elsewhere. Reopen Workshop before saving.");return false;}
            JSONArray root=new JSONArray();
            for(Team t:teams){
                JSONArray rows=new JSONArray();
                for(int[] m:t.mons){JSONArray row=new JSONArray();for(int v:m)row.put(v);rows.put(row);}
                root.put(new JSONObject().put("name",t.name).put("mons",rows));
            }
            String next=root.toString();
            if(!prefs.edit().putString("teams",next).commit())return false;
            loadedJson=next;return true;
        }catch(Exception e){return false;}
    }
    private void message(String text){Toast.makeText(context,text,Toast.LENGTH_LONG).show();}
    private int dp(int n){return Math.round(n*context.getResources().getDisplayMetrics().density);}
    private final class GameDialog extends Dialog {
        GameDialog(){super(context,android.R.style.Theme_Material_Light_NoActionBar_Fullscreen);}
        @Override public void onBackPressed(){back.run();}
        @Override public boolean dispatchKeyEvent(KeyEvent e){
            int code=e.getKeyCode();
            if(code==KeyEvent.KEYCODE_BUTTON_B){if(e.getAction()==KeyEvent.ACTION_UP)back.run();return true;}
            if(code==KeyEvent.KEYCODE_BUTTON_A){
                View v=getCurrentFocus();
                if(v!=null&&(v instanceof Button || v instanceof LinearLayout)&&v.isClickable()){
                    if(e.getAction()==KeyEvent.ACTION_UP)v.performClick();return true;
                }
                return super.dispatchKeyEvent(new KeyEvent(e.getAction(),KeyEvent.KEYCODE_DPAD_CENTER));
            }
            return super.dispatchKeyEvent(e);
        }
    }
    private GradientDrawable box(int fill,int edge,int radius,int stroke){
        GradientDrawable d=new GradientDrawable();d.setColor(fill);d.setCornerRadius(dp(radius));if(stroke>0)d.setStroke(dp(stroke),edge);return d;
    }
    private StateListDrawable interactive(int fill){
        StateListDrawable d=new StateListDrawable();
        d.addState(new int[]{android.R.attr.state_pressed},box(0xffe8dcc1,ACCENT,5,3));
        d.addState(new int[]{android.R.attr.state_focused},box(0xfffff5da,ACCENT,5,3));
        d.addState(new int[]{android.R.attr.state_selected},box(0xfffff3d2,BLUE,5,2));
        d.addState(new int[]{},box(fill,BORDER,5,1));return d;
    }
    private LinearLayout col(){LinearLayout l=new LinearLayout(context);l.setOrientation(LinearLayout.VERTICAL);return l;}
    private LinearLayout row(){LinearLayout l=new LinearLayout(context);l.setGravity(Gravity.CENTER_VERTICAL);return l;}
    private LinearLayout padded(){LinearLayout l=col();l.setPadding(dp(12),dp(8),dp(12),dp(10));return l;}
    private TextView text(String s,int size,int color,boolean label){
        TextView t=new TextView(context);t.setText(s);t.setTextSize(size);t.setTextColor(color);
        t.setTypeface(label&&size>=14?pixel:Typeface.create(label?"sans-serif-condensed":"sans-serif",label?Typeface.BOLD:Typeface.NORMAL));return t;
    }
    private void title(LinearLayout l,String s){TextView t=text(s,13,BLUE,true);t.setTypeface(pixel);t.setPadding(0,dp(7),0,dp(4));l.addView(t);}
    private void note(LinearLayout l,String s){TextView t=text(s,13,MUTED,false);t.setPadding(0,dp(4),0,dp(4));l.addView(t);}
    private Button button(LinearLayout l,String s,Runnable action){
        Button b=new Button(context);b.setText(s);b.setAllCaps(false);b.setTextSize(14);
        b.setTextColor(TEXT);b.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));b.setMinHeight(dp(38));b.setBackground(interactive(PANEL));b.setPadding(dp(10),dp(6),dp(10),dp(6));
        b.setFocusableInTouchMode(true);b.setOnClickListener(v->action.run());LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(0,dp(4),0,dp(4));l.addView(b,lp);return b;
    }
    private Button action(LinearLayout l,String s,Runnable run){
        Button b=button(l,s,run); LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(0,dp(42),1);p.setMargins(dp(3),0,dp(3),0);b.setLayoutParams(p);return b;
    }
    private void primary(Button b){
        StateListDrawable d=new StateListDrawable();
        d.addState(new int[]{android.R.attr.state_focused},box(0xffc44037,0xffffb854,5,3));
        d.addState(new int[]{android.R.attr.state_pressed},box(0xff9c2e30,0xffffb854,5,3));
        d.addState(new int[]{},box(0xffb73538,INK,5,1));
        b.setBackground(d);b.setTextColor(WHITE);
    }
    private View seal(){
        return new View(context){
            final android.graphics.Paint paint=new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
            @Override protected void onDraw(android.graphics.Canvas c){
                float w=getWidth(),h=getHeight(),cx=w*.5f,cy=h*.53f,r=Math.min(w,h)*.35f;
                paint.setColor(BLUE);c.drawRoundRect(0,0,w,h,dp(5),dp(5),paint);
                paint.setStyle(android.graphics.Paint.Style.STROKE);paint.setStrokeWidth(dp(2));paint.setColor(0xff436799);
                for(int i=-2;i<7;i++){float x=w*i/5f;c.drawLine(x,0,x+h,h,paint);}
                paint.setColor(0xfff0dec1);paint.setStrokeWidth(dp(3));c.drawOval(cx-r*1.65f,cy-r*.74f,cx+r*1.65f,cy+r*.74f,paint);c.drawOval(cx-r*1.25f,cy-r*.51f,cx+r*1.25f,cy+r*.51f,paint);
                paint.setStyle(android.graphics.Paint.Style.FILL);paint.setColor(ACCENT);c.drawCircle(cx,cy,r*.58f,paint);
                paint.setColor(WHITE);c.drawRect(cx-r*.34f,cy-r*.12f,cx+r*.34f,cy+r*.12f,paint);
                paint.setColor(WHITE);for(int i=0;i<3;i++){float x=cx+(i-1)*r*.65f;c.drawCircle(x,cy-r*.95f,dp(3),paint);}
            }
        };
    }
    private ScrollView scroll(LinearLayout l){ScrollView v=new ScrollView(context);v.setFillViewport(false);v.addView(l);return v;}
    private void page(String header,String subtitle,Runnable backAction){
        back=backAction;
        root=col();root.setBackgroundColor(BG);root.setPadding(dp(10),dp(8),dp(10),dp(8));
        LinearLayout top=row();top.setPadding(dp(13),dp(7),dp(9),dp(7));top.setBackground(box(INK,INK,5,0));
        LinearLayout identity=col();
        TextView brand=text("DIAULOS  //  BATTLE CLUB",10,0xffffc778,true);brand.setTypeface(pixel);identity.addView(brand);
        TextView h=text(header,22,WHITE,true);h.setMaxLines(1);h.setEllipsize(android.text.TextUtils.TruncateAt.END);identity.addView(h);
        top.addView(identity,new LinearLayout.LayoutParams(0,-2,1));
        Button close=button(top,"B  Back",backAction);close.setLayoutParams(new LinearLayout.LayoutParams(dp(93),dp(36)));
        root.addView(top);View stripe=new View(context);stripe.setBackgroundColor(ACCENT);root.addView(stripe,new LinearLayout.LayoutParams(-1,dp(3)));
        TextView sub=text(subtitle,12,MUTED,true);sub.setPadding(dp(4),dp(5),0,dp(5));root.addView(sub);
        body=col();root.addView(body,new LinearLayout.LayoutParams(-1,0,1));
        screen.setContentView(root);
    }
    void open(){
        if(teams==null)return;
        if(active!=null&&active.screen!=null&&active.screen.isShowing())return;
        active=this;screen=new GameDialog();screen.requestWindowFeature(Window.FEATURE_NO_TITLE);
        screen.setOnDismissListener(d->{if(active==this)active=null;});
        library();
        screen.show();
        Window w=screen.getWindow();
        if(w!=null){
            w.setLayout(-1,-1);w.setBackgroundDrawableResource(android.R.color.transparent);
            w.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
            WindowManager.LayoutParams params=w.getAttributes();params.layoutInDisplayCutoutMode=WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;w.setAttributes(params);
            w.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE|WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN);
            if(android.os.Build.VERSION.SDK_INT>=30&&w.getInsetsController()!=null)
                w.getInsetsController().hide(android.view.WindowInsets.Type.systemBars());
        }
    }
    private int count(Team t){int n=0;for(int[] v:t.mons)if(v[0]!=0)n++;return n;}
    private String speciesName(int species){return species==0?"Empty":dex.entries[species].name;}
    private String typeName(int t){return t>=0&&t<Words.TYPES[0].length?Words.TYPES[0][t]:"?";}
    private String types(int id){
        DexIndex.Entry e=dex.entries[id];return typeName(e.type1)+(e.type1==e.type2?"":" / "+typeName(e.type2));
    }
    private String moveName(int id){return id>0&&id<moves.length&&!moves[id].isEmpty()?moves[id]:id==0?"None":"Move #"+id;}
    private String itemName(int id){
        if(id==0)return "None";
        if(id<items.length&&!items[id].isEmpty())return items[id];
        return id<catalog.items.length&&!catalog.items[id].isEmpty()?catalog.items[id]:"Item #"+id;
    }
    private View sprite(int species,int size){
        Bitmap b=art.get(species);
        if(b!=null){
            ImageView image=new ImageView(context);
            BitmapDrawable drawable=new BitmapDrawable(context.getResources(),b);drawable.setFilterBitmap(false);
            image.setImageDrawable(drawable);image.setScaleType(ImageView.ScaleType.FIT_CENTER);
            image.setContentDescription(speciesName(species));image.setLayoutParams(new LinearLayout.LayoutParams(dp(size),dp(size)));return image;
        }
        TextView v=text(species==0?"+":String.format(Locale.ROOT,"%03d",species),size>=44?18:12,TEAL,true);
        v.setGravity(Gravity.CENTER);v.setBackground(box(0xffdce4de,BORDER,3,1));v.setLayoutParams(new LinearLayout.LayoutParams(dp(size),dp(size)));return v;
    }
    private void gamepad(AlertDialog dialog){
        dialog.setOnKeyListener((d,key,event)->{
            if(key==KeyEvent.KEYCODE_BUTTON_B){if(event.getAction()==KeyEvent.ACTION_UP)dialog.dismiss();return true;}
            if(key==KeyEvent.KEYCODE_BUTTON_A){
                View focus=dialog.getCurrentFocus();
                if(focus instanceof Button){if(event.getAction()==KeyEvent.ACTION_UP)focus.performClick();return true;}
                if(focus instanceof ListView){
                    ListView list=(ListView)focus;int pos=list.getSelectedItemPosition();
                    if(pos>=0){if(event.getAction()==KeyEvent.ACTION_UP)list.performItemClick(list.getSelectedView(),pos,list.getItemIdAtPosition(pos));return true;}
                }
            }
            return false;
        });
    }
    private TextView typeBadge(int type){
        TextView label=text(typeName(type),11,INK,true);label.setGravity(Gravity.CENTER);label.setMaxLines(1);
        label.setPadding(dp(4),dp(1),dp(4),dp(1));label.setBackground(box(BattlePanel.Board.typeColor(type),INK,3,1));
        return label;
    }
    private void library(){
        page("TEAM VAULT",teams.size()+" / "+LIMIT+" teams  •  "+(loader==null?"Build before playing · Stock Gen II reference":"Your shared library · Current game rules"),()->screen.dismiss());
        LinearLayout main=row();main.setGravity(Gravity.TOP);body.addView(main,new LinearLayout.LayoutParams(-1,0,1));
        LinearLayout list=padded();main.addView(scroll(list),new LinearLayout.LayoutParams(0,-1,2.2f));
        LinearLayout intro=padded();intro.setBackground(box(PANEL,INK,5,2));main.addView(intro,new LinearLayout.LayoutParams(0,-1,1));
        intro.addView(seal(),new LinearLayout.LayoutParams(-1,dp(82)));
        title(intro,"BATTLE CLUB");note(intro,"Prepare your party. Take it to the arena.");
        if(loader==null)note(intro,"Stock Gen II reference. Stadium checks cup eligibility at entry.");
        Button create=button(intro,"＋  New team",()->{
            if(teams.size()>=LIMIT){message("Library is full");return;}
            Team t=new Team("Team "+(teams.size()+1));teams.add(t);if(!save()){teams.remove(t);return;}selected=0;coverage=false;edit(t);
        });
        primary(create);
        if(teams.isEmpty()) {title(list,"NO TEAMS YET");note(list,"Create your first party. Nothing changes in your original saves.");}
        View first=null;
        for(Team t:teams){
            LinearLayout tile=col();tile.setPadding(dp(12),dp(8),dp(12),dp(8));tile.setBackground(interactive(CARD));
            tile.setFocusable(true);tile.setFocusableInTouchMode(true);tile.setClickable(true);
            LinearLayout head=row();TextView name=text(t.name,17,TEXT,true);name.setSingleLine(true);name.setEllipsize(android.text.TextUtils.TruncateAt.END);head.addView(name,new LinearLayout.LayoutParams(0,-2,1));head.addView(text(count(t)+"/6",13,TEAL,true));tile.addView(head);
            LinearLayout members=row();members.setPadding(0,dp(5),0,0);for(int[] v:t.mons){View icon=sprite(v[0],34);LinearLayout.LayoutParams lp=(LinearLayout.LayoutParams)icon.getLayoutParams();lp.setMargins(0,0,dp(5),0);members.addView(icon,lp);}tile.addView(members);
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(0,0,0,dp(7));list.addView(tile,lp);
            tile.setOnClickListener(v->{selected=0;coverage=false;edit(t);});
            if(first==null)first=tile;
        }
        View focus=first==null?create:first;focus.post(focus::requestFocus);
    }
    private void rename(Team t){
        EditText e=new EditText(context);e.setSingleLine(true);e.setText(t.name);e.setFilters(new InputFilter[]{new InputFilter.LengthFilter(40)});
        AlertDialog d=new AlertDialog.Builder(context).setTitle("Name your team").setView(e).setPositiveButton("Save",(a,b)->{
            String old=t.name,n=e.getText().toString().trim();t.name=n.isEmpty()?"Untitled team":n;if(!save())t.name=old;edit(t);
        }).setNegativeButton("Cancel",null).show();e.selectAll();
    }
    private void manage(Team t){
        page("MANAGE TEAM",t.name+"  •  "+count(t)+"/6  •  Local team library",()->edit(t));
        LinearLayout well=padded();well.setBackground(box(PANEL,INK,5,2));body.addView(well,new LinearLayout.LayoutParams(-1,-1));
        title(well,"TEAM NAME");EditText rename=new EditText(context);rename.setSingleLine(true);rename.setTextColor(TEXT);rename.setText(t.name);rename.setFilters(new InputFilter[]{new InputFilter.LengthFilter(40)});well.addView(rename);
        Button apply=button(well,"Save name",()->{String old=t.name,n=rename.getText().toString().trim();t.name=n.isEmpty()?"Untitled team":n;if(!save())t.name=old;else edit(t);});primary(apply);
        button(well,"Duplicate team",()->{if(teams.size()>=LIMIT){message("Library is full");return;}Team copy=new Team(t.name.length()>32?t.name.substring(0,32)+" copy":t.name+" copy");for(int j=0;j<SLOTS;j++)copy.mons[j]=t.mons[j].clone();teams.add(copy);if(save())edit(copy);else teams.remove(copy);});
        button(well,"Delete team",()->gamepad(new AlertDialog.Builder(context).setTitle("Delete "+t.name+"?").setMessage("Only this saved Workshop team will be removed.").setPositiveButton("Delete",(a,b)->{int idx=teams.indexOf(t);teams.remove(t);if(save())library();else teams.add(idx,t);}).setNegativeButton("Cancel",null).show()));
        apply.post(apply::requestFocus);
    }
    private void edit(Team team){
        page(team.name,"TEAM LAB  •  "+count(team)+"/6  •  "+(loader==null?"Stock Gen II":"Cup Lv. "+low+"–"+high+" · live chart"),this::library);
        LinearLayout split=row();split.setGravity(Gravity.TOP);body.addView(split,new LinearLayout.LayoutParams(-1,0,1));
        LinearLayout grid=col();split.addView(grid,new LinearLayout.LayoutParams(0,-1,1.95f));
        LinearLayout details=padded();details.setBackground(box(PANEL,INK,5,2));
        ScrollView info=scroll(details);LinearLayout.LayoutParams right=new LinearLayout.LayoutParams(0,-1,1.05f);right.setMargins(dp(10),0,0,0);split.addView(info,right);
        View[] cards=new View[SLOTS];
        // Six horizontal party plates, two columns by three rows. Artwork is dominant, metadata reads left-to-right.
        for(int r=0;r<3;r++){
            LinearLayout line=row();grid.addView(line,new LinearLayout.LayoutParams(-1,0,1));
            for(int c=0;c<2;c++){
                final int slot=r*2+c;int[] v=team.mons[slot];
                LinearLayout tile=row();tile.setId(View.generateViewId());cards[slot]=tile;
                tile.setPadding(dp(6),dp(3),dp(6),dp(3));tile.setBackground(interactive(CARD));tile.setFocusable(true);tile.setFocusableInTouchMode(true);tile.setClickable(true);tile.setSelected(slot==selected);
                View accent=new View(context);int type=v[0]==0?0xffcad3cb:BattlePanel.Board.typeColor(dex.entries[v[0]].type1);accent.setBackgroundColor(type);
                LinearLayout.LayoutParams ac=new LinearLayout.LayoutParams(dp(4),-1);ac.setMargins(0,dp(4),dp(4),dp(4));tile.addView(accent,ac);
                tile.addView(sprite(v[0],55));
                LinearLayout captions=col();captions.setPadding(dp(5),0,0,0);tile.addView(captions,new LinearLayout.LayoutParams(0,-2,1));
                TextView number=text(String.format(Locale.ROOT,"#%02d   %s",slot+1,v[0]==0?"": "LV "+v[1]),11,BLUE,true);captions.addView(number);
                TextView n=text(v[0]==0?"Add Pokémon":speciesName(v[0]),16,TEXT,false);n.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));n.setSingleLine(true);n.setEllipsize(android.text.TextUtils.TruncateAt.END);captions.addView(n);
                if(v[0]==0){TextView empty=text("Empty slot",11,MUTED,false);captions.addView(empty);}
                else{DexIndex.Entry e=dex.entries[v[0]];LinearLayout badges=row();badges.addView(typeBadge(e.type1));
                    if(e.type1!=e.type2){TextView second=typeBadge(e.type2);LinearLayout.LayoutParams bp=new LinearLayout.LayoutParams(-2,-2);bp.setMargins(dp(2),0,0,0);badges.addView(second,bp);}captions.addView(badges);}
                LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-1,1);lp.setMargins(dp(3),dp(3),dp(3),dp(3));line.addView(tile,lp);
                tile.setOnFocusChangeListener((focus,has)->{if(has){selected=slot;for(View other:cards)if(other!=null)other.setSelected(other==focus);if(!coverage)summary(details,team);}});
                tile.setOnClickListener(view->{selected=slot;species(team,slot);});
            }
        }
        for(int i=0;i<6;i++){
            if(i%2>0)cards[i].setNextFocusLeftId(cards[i-1].getId());
            if(i%2<1)cards[i].setNextFocusRightId(cards[i+1].getId());
            if(i>=2)cards[i].setNextFocusUpId(cards[i-2].getId());
            if(i<4)cards[i].setNextFocusDownId(cards[i+2].getId());
        }
        summary(details,team);
        LinearLayout foot=row();foot.setPadding(0,dp(8),0,0);body.addView(foot);
        action(foot,"Manage",()->manage(team));action(foot,coverage?"Pokémon":"Coverage",()->{coverage=!coverage;summary(details,team);});
        action(foot,"Remove",()->{if(team.mons[selected][0]==0)return;final int slot=selected;new AlertDialog.Builder(context).setTitle("Remove "+speciesName(team.mons[slot][0])+"?").setPositiveButton("Remove",(d,w)->{int[] old=team.mons[slot];team.mons[slot]=new int[FIELDS];if(!save())team.mons[slot]=old;edit(team);}).setNegativeButton("Cancel",null).show();});
        Button go=action(foot,loader==null?"Done":"Load into cup",()->{if(loader==null){library();return;}load(team);});primary(go);
        cards[selected].post(cards[selected]::requestFocus);
    }
    private void load(Team team){
        if(!save())return;int[] flat=new int[SLOTS*FIELDS];boolean any=false;for(int i=0;i<SLOTS;i++){System.arraycopy(team.mons[i],0,flat,i*FIELDS,FIELDS);any|=team.mons[i][0]!=0;}
        if(!any){message("Add a Pokémon first");return;}screen.dismiss();loader.load(flat);
    }
    private void statBars(LinearLayout parent,int[] mon){
        int[] values=WorkshopStats.values(dex.entries[mon[0]].stats,mon);
        String[] labels={"HP","ATK","DEF","SPD","SP.A","SP.D"};
        for(int i=0;i<values.length;i++){
            LinearLayout line=row();TextView label=text(labels[i],11,MUTED,true);line.addView(label,new LinearLayout.LayoutParams(dp(44),-2));
            LinearLayout bars=row();
            final int filled=Math.max(1,Math.min(10,(values[i]+19)/20));
            for(int j=0;j<10;j++){View bar=new View(context);bar.setBackgroundColor(j<filled?0xff318875:0xffdce1d7);LinearLayout.LayoutParams b=new LinearLayout.LayoutParams(0,dp(8),1);b.setMargins(dp(1),0,dp(1),0);bars.addView(bar,b);}
            line.addView(bars,new LinearLayout.LayoutParams(0,-2,1));TextView val=text(""+values[i],12,TEXT,true);val.setGravity(Gravity.RIGHT);line.addView(val,new LinearLayout.LayoutParams(dp(36),-2));parent.addView(line);
        }
    }
    private void compactStats(LinearLayout parent,int[] mon){
        int[] values=WorkshopStats.values(dex.entries[mon[0]].stats,mon);
        String[] labels={"HP","ATK","DEF","SPD","SP.A","SP.D"};
        for(int row=0;row<3;row++){
            LinearLayout line=row();
            for(int col=0;col<2;col++){
                int i=row*2+col;LinearLayout cell=row();cell.setPadding(0,dp(2),dp(4),dp(2));
                cell.addView(text(labels[i],10,MUTED,true),new LinearLayout.LayoutParams(dp(29),-2));
                LinearLayout bars=row();int segments=Math.max(1,Math.min(5,(values[i]+39)/40));
                for(int j=0;j<5;j++){View bar=new View(context);bar.setBackgroundColor(j<segments?0xff318875:0xffdce1d7);LinearLayout.LayoutParams b=new LinearLayout.LayoutParams(0,dp(7),1);b.setMargins(dp(1),0,dp(1),0);bars.addView(bar,b);}
                cell.addView(bars,new LinearLayout.LayoutParams(0,-2,1));
                TextView value=text(""+values[i],11,TEXT,true);value.setGravity(Gravity.RIGHT);cell.addView(value,new LinearLayout.LayoutParams(dp(26),-2));
                line.addView(cell,new LinearLayout.LayoutParams(0,-2,1));
            }
            parent.addView(line);
        }
    }
    private void summary(LinearLayout l,Team t){
        l.removeAllViews();
        if(coverage){
            title(l,"DEFENSIVE COVERAGE");
            note(l,"Incoming attacks • weak / resist or immune");
            for(int type=0;type<dex.types;type++){int weak=0,resist=0;for(int[] m:t.mons)if(m[0]!=0){DexIndex.Entry e=dex.entries[m[0]];int mul=dex.multiplier(type,e.type1,e.type2);if(mul>10)weak++;else if(mul<10)resist++;}
                if(weak==0&&resist==0)continue;LinearLayout line=row();TextView name=text(typeName(type),12,TEXT,true);line.addView(name,new LinearLayout.LayoutParams(0,-2,1));line.addView(text(weak+" / "+resist,12,weak>resist?RED:TEAL,true));l.addView(line);}
            if(count(t)==0)note(l,"Add Pokémon to see your team's matchups.");
            else {
                title(l,"ATTACK COVERAGE");note(l,"Stock damaging move types × active chart (not a damage prediction).");
                for(int target=0;target<dex.types;target++){
                    int hits=0;
                    for(int[] m:t.mons)if(m[0]!=0){
                        boolean strong=false;
                        for(int i=3;i<7;i++){int mid=m[i],mt=catalog.meta(mid,1);if(mid>0&&catalog.meta(mid,0)>1&&mt>=0&&mt<dex.types&&dex.multiplier(mt,target,target)>10){strong=true;break;}}
                        if(strong)hits++;
                    }
                    LinearLayout line=row();line.addView(text(typeName(target),12,TEXT,true),new LinearLayout.LayoutParams(0,-2,1));line.addView(text(hits+" / "+count(t),12,hits>0?TEAL:MUTED,true));l.addView(line);
                }
            }
            return;
        }
        int[] v=t.mons[selected];
        if(v[0]==0){title(l,"SLOT "+(selected+1));note(l,"Select this slot to add a Pokémon. Natural stats are the default.");return;}
        title(l,"TRAINER CARD / "+(selected+1));
        TextView name=text(speciesName(v[0]),18,TEXT,false);name.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));l.addView(name);
        TextView sub=text("Lv. "+v[1]+"  •  "+types(v[0]),12,MUTED,false);sub.setPadding(0,0,0,dp(5));l.addView(sub);
        compactStats(l,v);
        title(l,"MOVES");for(int i=3;i<7;i++)if(v[i]!=0){LinearLayout move=row();int mt=catalog.meta(v[i],1);View accent=new View(context);accent.setBackgroundColor(BattlePanel.Board.typeColor(mt));LinearLayout.LayoutParams ac=new LinearLayout.LayoutParams(dp(4),dp(13));ac.setMargins(0,0,dp(5),0);move.addView(accent,ac);TextView m=text(moveName(v[i]),12,TEXT,false);move.addView(m);l.addView(move);}
        note(l,"Held: "+itemName(v[2]));
        if(loader!=null){title(l,"CUP CHECK");boolean warning=false;
            if(v[1]<low||v[1]>high){note(l,"Level outside current range.");warning=true;}
            if(v[2]!=0&&(v[2]>=items.length||items[v[2]].isEmpty())){note(l,"Held item not available in this cup.");warning=true;}
            if(unique==1&&WorkshopStats.duplicate(t.mons,selected,0)){note(l,"Duplicate species.");warning=true;}
            if(WorkshopStats.duplicate(t.mons,selected,2)){note(l,"Duplicate held item.");warning=true;}
            if(!warning)note(l,"Basic checks passed; Stadium checks moves and eligibility on load.");
            if(cap>0)note(l,"Battle trio cap: "+cap+" total levels.");
        }
    }
    private void species(Team t,int slot){
        int existing=t.mons[slot][0];if(existing!=0)mon(t,slot,existing);else pickSpecies(t,slot);
    }
    private void pickSpecies(Team t,int slot){
        page("CHOOSE POKÉMON","251 species  •  Search name or Pokédex number",()->edit(t));
        EditText search=new EditText(context);search.setSingleLine(true);search.setHint("Search Pokémon…");body.addView(search);
        ListView list=new ListView(context);body.addView(list,new LinearLayout.LayoutParams(-1,0,1));
        ArrayList<Integer> ids=new ArrayList<>();
        ArrayAdapter<Integer> a=new ArrayAdapter<Integer>(context,android.R.layout.simple_list_item_1){
            @Override public View getView(int position,View old,android.view.ViewGroup parent){
                int species=getItem(position);LinearLayout plate=row();plate.setPadding(dp(8),dp(4),dp(8),dp(4));plate.addView(sprite(species,42));LinearLayout labels=col();labels.setPadding(dp(8),0,0,0);TextView name=text(DexIndex.number(species)+"  "+speciesName(species),16,TEXT,false);name.setTypeface(Typeface.create("sans-serif-condensed",Typeface.BOLD));labels.addView(name);labels.addView(text(types(species),12,MUTED,false));plate.addView(labels,new LinearLayout.LayoutParams(0,-2,1));return plate;
            }
        };list.setAdapter(a);
        list.setDivider(new android.graphics.drawable.ColorDrawable(BORDER));list.setDividerHeight(dp(1));
        Runnable refresh=()->{String q=DexIndex.normalize(search.getText().toString());ids.clear();a.clear();for(int i=1;i<=DexIndex.COUNT;i++){
            if(dex.entries[i].search.contains(q)||DexIndex.number(i).startsWith(q)||Integer.toString(i).startsWith(q)){ids.add(i);a.add(i);}
        }a.notifyDataSetChanged();list.setSelection(0);};
        search.addTextChangedListener(watcher(refresh));list.setOnItemClickListener((p,row,pos,id)->{if(pos<ids.size())mon(t,slot,ids.get(pos));});
        refresh.run();list.post(list::requestFocus);
    }
    private TextWatcher watcher(Runnable refresh){return new TextWatcher(){public void beforeTextChanged(CharSequence s,int start,int count,int after){}public void onTextChanged(CharSequence s,int start,int before,int count){refresh.run();}public void afterTextChanged(Editable e){}};}
    private EditText input(LinearLayout l,String name,String value,boolean number,int max){
        title(l,name);EditText e=new EditText(context);e.setSingleLine();e.setTextColor(TEXT);e.setTextSize(16);e.setBackground(box(0xfffffdf6,BORDER,4,1));e.setPadding(dp(8),dp(6),dp(8),dp(6));e.setInputType(number?InputType.TYPE_CLASS_NUMBER:InputType.TYPE_CLASS_TEXT);e.setFilters(new InputFilter[]{new InputFilter.LengthFilter(max)});e.setText(value);l.addView(e);return e;
    }
    private Spinner spinner(LinearLayout l,String name,String[] options,int selected){
        title(l,name);Spinner v=new Spinner(context,Spinner.MODE_DIALOG);
        ArrayAdapter<String> a=new ArrayAdapter<>(context,android.R.layout.simple_spinner_item,options);a.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);v.setAdapter(a);v.setSelection(Math.max(0,Math.min(options.length-1,selected)));l.addView(v);return v;
    }
    private void movePicker(LinearLayout parent,int slot,int[] selected,int species,EditText level){
        Button trigger=button(parent,(slot+1)+"  "+moveName(selected[slot]),()->{});
        trigger.setTextSize(12);trigger.setSingleLine(true);trigger.setEllipsize(android.text.TextUtils.TruncateAt.END);
        trigger.setOnClickListener(view->{
            LinearLayout l=padded();l.setBackgroundColor(BG);
            title(l,"MOVE "+(slot+1)+" / "+speciesName(species));note(l,"Stock Gen II move data • Stadium checks full legality on load.");
            EditText search=new EditText(context);search.setSingleLine(true);search.setHint("Search moves…");l.addView(search);
            String[] types=new String[Words.TYPES[0].length+1];types[0]="All types";System.arraycopy(Words.TYPES[0],0,types,1,types.length-1);
            LinearLayout filters=row();l.addView(filters);LinearLayout filter=col();filters.addView(filter,new LinearLayout.LayoutParams(0,-2,1));
            Spinner type=spinner(filter,"TYPE",types,0);CheckBox learned=new CheckBox(context);learned.setText("Level-up at current level");filters.addView(learned,new LinearLayout.LayoutParams(0,-2,1));
            ListView list=new ListView(context);l.addView(list,new LinearLayout.LayoutParams(-1,0,1));
            ArrayList<Integer> ids=new ArrayList<>();ArrayAdapter<String> adapter=new ArrayAdapter<>(context,android.R.layout.simple_list_item_1);list.setAdapter(adapter);
            Runnable refresh=()->{
                adapter.clear();ids.clear();int lv;try{lv=Integer.parseInt(level.getText().toString());}catch(Exception e){lv=1;}
                for(MoveChoices m:MoveChoices.search(moves,search.getText().toString())){
                    int id=m.id,t=catalog.meta(id,1),learnAt=catalog.learnLevel(species,id);
                    if(id!=0&&type.getSelectedItemPosition()!=0&&t!=type.getSelectedItemPosition()-1)continue;
                    if(id!=0&&learned.isChecked()&&(learnAt==0||learnAt>lv))continue;
                    String data=id==0?"":(" · "+typeName(t)+"  PWR "+(catalog.meta(id,0)<=1?"—":catalog.meta(id,0))+"  ACC "+catalog.meta(id,2)+"  PP "+catalog.meta(id,3)+(learnAt>0?"  · Lv."+learnAt:""));
                    ids.add(id);adapter.add(moveName(id)+data);
                }
                adapter.notifyDataSetChanged();list.setSelection(0);
            };
            search.addTextChangedListener(watcher(refresh));learned.setOnCheckedChangeListener((b,on)->refresh.run());type.setOnItemSelectedListener(new android.widget.AdapterView.OnItemSelectedListener(){public void onItemSelected(AdapterView<?> p,View v,int pos,long id){refresh.run();}public void onNothingSelected(AdapterView<?> p){}});
            Dialog d=new Dialog(context,android.R.style.Theme_Material_Light_NoActionBar_Fullscreen);
            d.setContentView(l);button(l,"B  Back",d::dismiss);
            d.setOnKeyListener((dialog,key,event)->{
                if(key==KeyEvent.KEYCODE_BUTTON_B){if(event.getAction()==KeyEvent.ACTION_UP)d.dismiss();return true;}
                if(key==KeyEvent.KEYCODE_BUTTON_A){
                    View focus=d.getCurrentFocus();
                    if(focus instanceof Button){if(event.getAction()==KeyEvent.ACTION_UP)focus.performClick();return true;}
                    if(focus==list&&list.getSelectedItemPosition()>=0){int pos=list.getSelectedItemPosition();if(event.getAction()==KeyEvent.ACTION_UP)list.performItemClick(list.getSelectedView(),pos,list.getItemIdAtPosition(pos));return true;}
                }
                return false;
            });
            list.setOnItemClickListener((p,r,index,id)->{if(index<ids.size()){selected[slot]=ids.get(index);trigger.setText((slot+1)+"  "+moveName(selected[slot]));d.dismiss();}});
            refresh.run();d.show();Window w=d.getWindow();if(w!=null){w.setLayout(-1,-1);w.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN|WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);}
            list.requestFocus();
        });
    }
    private void mon(Team t,int slot,int species){
        int[] old=t.mons[slot];int[] v=old[0]==species?old.clone():new int[FIELDS];
        if(old[0]!=species){v[0]=species;v[1]=WorkshopDefaults.level(low,high);WorkshopDefaults.training(v,false);
            int[] suggested=defaults[species]!=null?defaults[species]:catalog.starting(species,v[1]);for(int i=0;i<4;i++)v[3+i]=suggested[i];}
        page(speciesName(species),"BUILD  •  "+types(species)+"  •  Natural training by default",()->edit(t));
        LinearLayout columns=row();columns.setGravity(Gravity.TOP);body.addView(columns,new LinearLayout.LayoutParams(-1,0,1));
        LinearLayout left=padded(),right=padded();left.setBackground(box(PANEL,INK,5,2));right.setBackground(box(PANEL,INK,5,2));
        columns.addView(scroll(left),new LinearLayout.LayoutParams(0,-1,1));LinearLayout.LayoutParams rp=new LinearLayout.LayoutParams(0,-1,1);rp.setMargins(dp(8),0,0,0);columns.addView(scroll(right),rp);
        LinearLayout overview=row();overview.addView(sprite(species,64));LinearLayout ov=padded();title(ov,"CURRENT BUILD");note(ov,"Lv. "+v[1]+"   "+types(species));overview.addView(ov);left.addView(overview);
        StringBuilder nick=new StringBuilder();for(int i=14;i<FIELDS&&v[i]!=0;i++)nick.append((char)v[i]);
        LinearLayout basics=row();left.addView(basics);
        LinearLayout nickField=col(),levelField=col();basics.addView(nickField,new LinearLayout.LayoutParams(0,-2,2));
        LinearLayout.LayoutParams levelLp=new LinearLayout.LayoutParams(0,-2,1);levelLp.setMargins(dp(6),0,0,0);basics.addView(levelField,levelLp);
        EditText nickname=input(nickField,"NICKNAME",nick.toString(),false,10);
        EditText level=input(levelField,"LEVEL",""+v[1],true,3);
        title(left,"MOVE SET");int[] selectedMoves=Arrays.copyOfRange(v,3,7);
        for(int r=0;r<2;r++){LinearLayout movesRow=row();left.addView(movesRow);
            for(int c=0;c<2;c++){LinearLayout moveCell=col();LinearLayout.LayoutParams mlp=new LinearLayout.LayoutParams(0,-2,1);mlp.setMargins(dp(2),0,dp(2),0);movesRow.addView(moveCell,mlp);movePicker(moveCell,r*2+c,selectedMoves,species,level);}}

        ArrayList<Integer> itemIds=new ArrayList<>();ArrayList<String> itemNames=new ArrayList<>();itemIds.add(0);itemNames.add("None");
        int item=0;
        for(int i=1;i<items.length;i++)if(!items[i].trim().isEmpty()){if(i==v[2])item=itemIds.size();itemIds.add(i);itemNames.add(items[i]);}
        if(v[2]!=0&&item==0){item=itemIds.size();itemIds.add(v[2]);itemNames.add(itemName(v[2])+" (saved; unavailable)");}
        Spinner held=spinner(left,"HELD ITEM",itemNames.toArray(new String[0]),item);
        title(right,"STATS");LinearLayout stat=col();right.addView(stat);statBars(stat,v);
        Button natural=button(right,"Natural training",()->{});Button perfect=button(right,"Perfect training (optional)",()->{});
        title(right,"TRAINING DETAILS");String[] names={"Attack DV","Defense DV","Speed DV","Special DV"};
        EditText[] dvs=new EditText[4];for(int i=0;i<4;i++)dvs[i]=input(right,names[i]+" (0–15)",""+WorkshopDefaults.dv(v[7],i),true,2);
        button(right,"Make shiny (Gen II DVs)",()->{dvs[0].setText("15");for(int i=1;i<4;i++)dvs[i].setText("10");});
        String[] expNames={"HP","Attack","Defense","Speed","Special"};EditText[] exp=new EditText[5];for(int i=0;i<5;i++)exp[i]=input(right,expNames[i]+" Stat Exp",""+v[8+i],true,5);
        EditText happy=input(right,"Friendship (0–255)",""+v[13],true,3);
        java.util.function.Consumer<Boolean> training=maxed->{int[] preset=new int[FIELDS];WorkshopDefaults.training(preset,maxed);for(int i=0;i<4;i++)dvs[i].setText(""+WorkshopDefaults.dv(preset[7],i));for(int i=0;i<5;i++)exp[i].setText(""+preset[8+i]);happy.setText(""+preset[13]);};
        natural.setOnClickListener(view->training.accept(false));perfect.setOnClickListener(view->training.accept(true));
        Runnable preview=()->{try{int[] m=v.clone();m[1]=num(level,1,100);m[7]=0;for(int i=0;i<4;i++)m[7]=(m[7]<<4)|num(dvs[i],0,15);for(int i=0;i<5;i++)m[8+i]=num(exp[i],0,65535);stat.removeAllViews();statBars(stat,m);}catch(Exception ignored){}};
        level.addTextChangedListener(watcher(preview));for(EditText e:dvs)e.addTextChangedListener(watcher(preview));for(EditText e:exp)e.addTextChangedListener(watcher(preview));
        LinearLayout foot=row();foot.setPadding(0,dp(8),0,0);body.addView(foot);
        action(foot,"Cancel",()->edit(t));
        action(foot,"Change species",()->pickSpecies(t,slot));
        Button save=action(foot,"Save Pokémon",()->{try{
            int[] next=v.clone();next[1]=num(level,1,100);next[2]=itemIds.get(held.getSelectedItemPosition());
            for(int i=0;i<4;i++){next[3+i]=selectedMoves[i];for(int j=0;j<i;j++)if(next[3+i]!=0&&next[3+i]==next[3+j])throw new IllegalArgumentException("Moves must be unique");}
            if(next[3]==0)throw new IllegalArgumentException("Select at least one move in slot 1");
            next[7]=0;for(int i=0;i<4;i++)next[7]=(next[7]<<4)|num(dvs[i],0,15);
            for(int i=0;i<5;i++)next[8+i]=num(exp[i],0,65535);next[13]=num(happy,0,255);
            String n=nickname.getText().toString().trim().toUpperCase(Locale.ROOT);if(!n.matches("[A-Z0-9 .!?'-]{0,10}"))throw new IllegalArgumentException("Use up to 10 English characters");
            Arrays.fill(next,14,FIELDS,0);for(int i=0;i<n.length();i++)next[14+i]=n.charAt(i);
            t.mons[slot]=next;if(!save()){t.mons[slot]=old;throw new IllegalArgumentException("Could not save");}selected=slot;edit(t);
        }catch(Exception e){message(e.getMessage()==null?"Check the values":e.getMessage());}});
        primary(save);save.post(save::requestFocus);
    }
    private static int num(EditText e,int min,int max){int n=Integer.parseInt(e.getText().toString());if(n<min||n>max)throw new IllegalArgumentException("Enter a value between "+min+" and "+max);return n;}
}
