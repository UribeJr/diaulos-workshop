package io.github.exusxt.diaulosds;

// Formula from Pokemon_CalculateStat / StatExpSqrt in game/src/615D0.c.
final class WorkshopStats {
    static int value(int base,int level,int dvs,int statExp,int stat){
        int dv=stat==0?((dvs&0x1000)>>9)|((dvs&0x100)>>6)|((dvs&0x10)>>3)|(dvs&1):
                WorkshopDefaults.dv(dvs,Math.min(3,stat-1));
        int effort=Math.min(255,(int)Math.ceil(Math.sqrt(Math.max(0,statExp))))/4;
        return Math.min(999,((base+dv)*2+effort)*level/100+(stat==0?level+10:5));
    }
    static int[] values(int[] base,int[] mon) {
        int[] actual=new int[6];
        for(int i=0;i<6;i++)actual[i]=value(base[i],mon[1],mon[7],mon[8+Math.min(i,4)],i);
        return actual;
    }
    static boolean duplicate(int[][] team,int slot,int field){
        int value=team[slot][field];if(value==0)return false;
        for(int i=0;i<team.length;i++)if(i!=slot&&team[i][0]!=0&&team[i][field]==value)return true;
        return false;
    }
}
