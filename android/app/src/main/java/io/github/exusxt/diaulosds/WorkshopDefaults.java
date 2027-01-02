package io.github.exusxt.diaulosds;

// Gen 2 DVs, stat experience and friendship. Keep already saved builds unchanged.
final class WorkshopDefaults {
    static final int NATURAL_DVS=0x7887; // 7, 8, 8, 7; derived HP DV is 9
    static final int PERFECT_DVS=0xffff;
    static int level(int low,int high) { return Math.max(1,Math.min(100,Math.max(low,Math.min(50,high)))); }
    static int dv(int value,int index) { return (value>>(12-index*4))&15; }
    static void training(int[] v,boolean perfect) {
        v[7]=perfect ? PERFECT_DVS : NATURAL_DVS;
        java.util.Arrays.fill(v,8,13,perfect ? 65535 : 0);
        v[13]=perfect ? 255 : 70;
    }
}
