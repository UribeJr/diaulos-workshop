package io.github.exusxt.diaulosds;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.util.LruCache;
import java.io.File;
import java.io.FileOutputStream;

// On-device thumbnails only. Native icon pixels are taken from the player's own ROM.
final class WorkshopArt {
    private final boolean live;
    private final String romPath;
    private final File directory;
    private final LruCache<Integer,Bitmap> icons=new LruCache<>(80);
    WorkshopArt(Context c,boolean live,String romPath){
        this.live=live;this.romPath=romPath;directory=new File(c.getCacheDir(),"workshop-native-icons-v1");
    }
    Bitmap get(int species) {
        if(species<1||species>251)return null;
        Bitmap b=icons.get(species);if(b!=null)return b;
        File file=new File(directory,species+".png");
        if(live||romPath!=null){
            int[] pixels=live?BattlePanel.icon(species):WorkshopRomIcons.read(romPath,species);
            if(pixels!=null&&pixels.length==1601&&pixels[0]==40){
                b=Bitmap.createBitmap(pixels,1,40,40,40,Bitmap.Config.ARGB_8888);
                if(!file.exists()){
                    directory.mkdirs();try(FileOutputStream out=new FileOutputStream(file)){b.compress(Bitmap.CompressFormat.PNG,100,out);}catch(Exception ignored){}
                }
            }
        }
        if(b==null&&file.exists())b=BitmapFactory.decodeFile(file.getPath());
        if(b!=null)icons.put(species,b);
        return b;
    }
}
