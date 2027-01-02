package io.github.exusxt.diaulosds;

import java.io.RandomAccessFile;

// Read only the exact icon records from the user's already validated, big-endian ROM.
// The EU offset is derived from the existing european_rom.cpp segment mapping (+0x380).
// This parser never changes, copies or ships the ROM.
final class WorkshopRomIcons {
    static final int SIZE=40, PIXELS=SIZE*SIZE, ROM_SIZE=64*1024*1024;
    static int[] read(String path,int species) {
        if(path==null||path.isEmpty()||species<1||species>251)return null;
        try(RandomAccessFile file=new RandomAccessFile(path,"r")){
            if(file.length()!=ROM_SIZE||file.readInt()!=0x80371240)return null;
            file.seek(0x3b);int region=file.readInt();
            long table=region==0x4e503345?0x437620L:region==0x4e503350?0x4379a0L:0; // NP3E, NP3P
            if(table==0)return null;
            int archive=species==235?18:4,index=species==235?1:species;
            file.seek(table+4L*archive);long base=Integer.toUnsignedLong(file.readInt());
            if(base==0||base+16>ROM_SIZE)return null;
            file.seek(base+12);long count=Integer.toUnsignedLong(file.readInt());
            if(index>count||base+16L*(index+1)>ROM_SIZE)return null;
            file.seek(base+16L*index);long offset=Integer.toUnsignedLong(file.readInt()),length=Integer.toUnsignedLong(file.readInt());
            long start=base+offset;
            if(length!=PIXELS*2||start<base||start+length>ROM_SIZE)return null;
            file.seek(start);byte[] raw=new byte[PIXELS*2];file.readFully(raw);
            int[] out=new int[1+PIXELS];out[0]=SIZE;
            for(int i=0;i<PIXELS;i++){
                int v=(raw[2*i]&255)<<8|(raw[2*i+1]&255);
                out[i+1]=((v&1)!=0?0xff000000:0)|((v>>11&31)*255/31)<<16|((v>>6&31)*255/31)<<8|((v>>1&31)*255/31);
            }
            return out;
        }catch(Exception ignored){return null;}
    }
}
