package io.github.exusxt.diaulosds;
import java.io.File;
import java.io.RandomAccessFile;
final class WorkshopRomTest {
    public static void main(String[] args)throws Exception{
        File p=File.createTempFile("workshop-icon-fixture",".bin");
        try{
            for(boolean eu:new boolean[]{false,true}){
                try(RandomAccessFile f=new RandomAccessFile(p,"rw")){
                    f.setLength(WorkshopRomIcons.ROM_SIZE);
                    f.seek(0);f.writeInt(0x80371240);
                    f.seek(0x3b);f.writeInt(eu?0x4e503350:0x4e503345);
                    long table=eu?0x4379a0L:0x437620L,base=0x500000;
                    f.seek(table+4*4);f.writeInt((int)base);
                    f.seek(base+12);f.writeInt(251);
                    f.seek(base+6*16);f.writeInt(0x3000);f.writeInt(3200);
                    f.seek(base+0x3000);f.writeShort(0xf801);f.writeShort(0x07c1);f.writeShort(0x003f);
                    f.seek(table+18*4);f.writeInt(0x600000);
                    f.seek(0x60000c);f.writeInt(1);
                    f.seek(0x600010);f.writeInt(32);f.writeInt(3200);
                    f.seek(0x600020);f.writeShort(0x003f);
                }
                int[] pix=WorkshopRomIcons.read(p.getPath(),6);
                if(pix==null||pix.length!=1601||pix[1]!=0xffff0000||pix[2]!=0xff00ff00||pix[3]!=0xff0000ff)throw new AssertionError("Decode icon RGBA5551");
                int[] smeargle=WorkshopRomIcons.read(p.getPath(),235);
                if(smeargle==null||smeargle[1]!=0xff0000ff)throw new AssertionError("Smeargle archive");
                if(WorkshopRomIcons.read(p.getPath(),7)!=null||WorkshopRomIcons.read(p.getPath(),252)!=null)throw new AssertionError("Reject malformed or unsupported");
            }
            try(RandomAccessFile f=new RandomAccessFile(p,"rw")){f.setLength(0);}
            if(WorkshopRomIcons.read(p.getPath(),6)!=null)throw new AssertionError("Truncated file");
        }finally{p.delete();}
        System.out.println("Workshop USA/EU icon bounds, decoding and special archive passed");
    }
}
