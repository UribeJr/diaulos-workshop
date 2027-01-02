package io.github.exusxt.diaulosds;
final class WorkshopUiTest {
    static void check(boolean test,String message) { if(!test) throw new AssertionError(message); }
    static void geometry(int w,int h,int inset) {
        OverlayPlan plan=new OverlayPlan(w,h,inset,inset,inset,inset,8,100,36);
        for(int[] r:new int[][]{plan.panel,plan.toggle,plan.workshop}) {
            check(r[0]>=inset && r[1]>=inset && r[2]<=w-inset && r[3]<=h-inset,"Bounds");
            check(r[2]>r[0] && r[3]>r[1],"Nonempty");
        }
        check(plan.toggle[0]>=plan.workshop[2],"Buttons separate");
        check(plan.panel[1]>=plan.toggle[3],"Below buttons");
        check((plan.panel[2]-plan.panel[0])*3<=(plan.panel[3]-plan.panel[1])*4,"Panel not wider than 4:3");
    }
    public static void main(String[] args) {
        geometry(1334,750,0);geometry(1280,720,12);geometry(1920,1080,24);geometry(720,1280,0);
        check(WorkshopDefaults.level(1,100)==50,"Prime level");
        check(WorkshopDefaults.level(50,55)==50,"Poke level");
        check(WorkshopDefaults.level(5,5)==5,"Little cup level");
        check(WorkshopDefaults.level(100,100)==100,"Fixed level");
        int[] v=new int[24];v[0]=25;v[1]=42;v[3]=85;
        WorkshopDefaults.training(v,false);
        check(v[7]==0x7887 && v[8]==0 && v[12]==0 && v[13]==70,"Natural stats");
        check(WorkshopDefaults.dv(v[7],0)==7 && WorkshopDefaults.dv(v[7],1)==8,"DVs");
        WorkshopDefaults.training(v,true);
        check(v[7]==65535 && v[8]==65535 && v[12]==65535 && v[13]==255,"Perfect stats");
        check(v[0]==25 && v[1]==42 && v[3]==85,"Species, level and moves unchanged");
        int[] natural=new int[24];natural[0]=6;natural[1]=50;WorkshopDefaults.training(natural,false);
        int[] stats=WorkshopStats.values(new int[]{78,84,78,100,109,85},natural);
        check(java.util.Arrays.equals(stats,new int[]{147,96,91,113,121,97}),"Natural Charizard lv 50 stats");
        check(WorkshopStats.value(109,100,0xffff,65535,4)==316,"Perfect stat exp clamps square root to 255");
        int[][] team={natural,natural.clone(),new int[24]};
        check(WorkshopStats.duplicate(team,0,0)&&!WorkshopStats.duplicate(team,0,2),"Species duplicates, no item duplicates");
        String[] names={"","Thunder Punch","Aerial Ace","","Thunderbolt","Ice Punch"};
        java.util.ArrayList<MoveChoices> all=MoveChoices.search(names,"");
        check(all.size()==5 && all.get(0).id==0 && all.get(1).id==2 && all.get(4).id==4,"Sorted, real IDs");
        check(MoveChoices.search(names,"THUNDER").size()==2,"Case-insensitive contains");
        check(MoveChoices.search(names,"thunder-punch").get(0).id==1,"Punctuation normalization");
        check(MoveChoices.search(names,"zzzz").isEmpty(),"Empty results");
        System.out.println("Workshop UI geometry, natural training and move search tests passed");
    }
}
