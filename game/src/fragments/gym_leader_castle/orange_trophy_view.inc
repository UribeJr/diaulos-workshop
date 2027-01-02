// Native Palace of Victory: real badge art and a cropped anime Winner's Trophy.
// Included after the Castle's Android-specific Orange rendering helpers.
static u8 sOrangeRewardBadgeTiles[4][48*48*2];
static u8 sOrangeRewardCupTiles[96*96*2];
static int sOrangeRewardTextureReady;
static int sOrangeRewardFrame;
static u16 OrangeAwardPixel(u32 rgba,unsigned bg) {
    unsigned a=rgba&255;
    unsigned r=(((rgba>>24)&255)*a+((bg>>16)&255)*(255-a))/255;
    unsigned g=(((rgba>>16)&255)*a+((bg>>8)&255)*(255-a))/255;
    unsigned b=(((rgba>>8)&255)*a+(bg&255)*(255-a))/255;
    return (u16)(((r>>3)<<11)|((g>>3)<<6)|((b>>3)<<1)|1);
}
static void OrangePrepareRewards(void) {
    if(sOrangeRewardTextureReady)return;
    for(int i=0;i<4;i++)for(int y=0;y<48;y++)for(int x=0;x<48;x++)
        OrangeMapStoreTilePixel(sOrangeRewardBadgeTiles[i],(y/16)*3+x/16,x%16,y%16,
            OrangeAwardPixel(DiaulosDsOrangeBadgePixel(i,x,y),0x183649));
    for(int y=0;y<96;y++)for(int x=0;x<96;x++)
        OrangeMapStoreTilePixel(sOrangeRewardCupTiles,(y/16)*6+x/16,x%16,y%16,
            OrangeAwardPixel(DiaulosDsOrangeTrophyPixel(x,y),0x183649));
    sOrangeRewardTextureReady=1;
}
static void OrangeTrophyDraw(int progress,int celebration) {
    if(progress<0)progress=0;
    if(progress>5)progress=5;
    int badges=progress<4?progress:4,champion=progress==5;
    OrangePrepareRewards();
    gSPDisplayList(D_800D0510++,D_80094D90);
    OrangeMapRect(0,0,640,480,0x102638);
    OrangeMapRect(0,56,640,2,0xE6BE73);
    OrangeMapRect(16,73,346,359,0x294A5A);
    OrangeMapRect(18,75,342,355,0x132E40);
    OrangeMapRect(376,73,248,359,champion?0xE6BE73:0x486579);
    OrangeMapRect(378,75,244,355,0x183649);
    for(int i=0;i<4;i++){
        int x=28+(i%2)*165,y=96+(i/2)*160;
        OrangeMapRect(x,y,157,149,i<badges?0xE6BE73:0x486579);
        OrangeMapRect(x+2,y+2,153,145,0x183649);
        if(i>=badges)OrangeMapRect(x+34,y+9,89,89,0x122B3B);
    }
    OrangeMapRect(0,438,640,42,0x142F42);
    OrangeMapRect(0,438,640,2,0xE6BE73);
    if(celebration&&champion){
        // Small gold sparkles; all artwork remains the original award.
        if(sOrangeRewardFrame<240)sOrangeRewardFrame++;
        if(sOrangeRewardFrame<180)for(int i=0;i<12;i++){
            int x=387+(i*47+13)%226,y=86+(i*31+sOrangeRewardFrame/2)%196;
            int phase=(i*7+sOrangeRewardFrame/5)%12;
            if(phase<5){OrangeMapRect(x-2,y,5,1,0xF9E7A2);OrangeMapRect(x,y-2,1,5,0xF9E7A2);}
        }
    }else sOrangeRewardFrame=0;
    OrangeMapTextureMode();
    for(int i=0;i<badges;i++){
        int x=28+(i%2)*165,y=96+(i/2)*160;
        OrangeEntranceDrawTiles(sOrangeRewardBadgeTiles[i],x+35,y+8,87,3);
    }
    if(champion)OrangeEntranceDrawTiles(sOrangeRewardCupTiles,405,93,190,6);
    Font_ResetDrawState();
    Font_SetActive(16,0);Font_SetEnvColor(255,240,204,255);
    Font_Printf(17,8,"PALACE OF VICTORY");
    Font_SetActive(8,0);Font_SetEnvColor(177,211,226,255);
    Font_Printf(18,35,"ORANGE LEAGUE  /  TROPHY ROOM");
    Font_SetEnvColor(255,240,204,255);
    Font_Printf(414,25,"%d / 4 BADGES",badges);
    for(int i=0;i<4;i++){
        static const char* names[]={"CORAL-EYE","SEA RUBY","SPIKE SHELL","JADE STAR"};
        int x=28+(i%2)*165,y=96+(i/2)*160;
        if(i>=badges){
            Font_SetEnvColor(151,168,181,255);
            Font_PrintfAligned(x+78,y+45,1,"LOCKED");
        }
        Font_SetEnvColor(255,240,204,255);
        Font_PrintfAligned(x+78,y+102,1,"%s",names[i]);
        Font_SetEnvColor(i<badges?109:151,i<badges?226:168,i<badges?192:181,255);
        Font_PrintfAligned(x+78,y+125,1,i<badges?"EARNED":"NOT EARNED");
    }
    Font_SetActive(16,0);Font_SetEnvColor(255,240,204,255);
    if(!champion)Font_PrintfAligned(500,160,1,"WINNER'S TROPHY");
    Font_PrintfAligned(500,296,1,champion?"CHAMPION!":"FINAL CHALLENGE");
    Font_SetActive(8,0);
    Font_SetEnvColor(champion?249:177,champion?204:211,champion?96:226,255);
    if(champion){
        Font_PrintfAligned(500,323,1,"WINNER'S TROPHY");
        Font_PrintfAligned(500,347,1,"HONORABLE TRAINER");
        Font_PrintfAligned(500,375,1,"13 BATTLES CLEARED");
    }else if(badges==4){
        Font_PrintfAligned(500,209,1,"DRAKE AWAITS");
        Font_PrintfAligned(500,325,1,"PUMMELO UNLOCKED");
        Font_PrintfAligned(500,352,1,"DEFEAT DRAKE");
    }else{
        Font_PrintfAligned(500,209,1,"LOCKED");
        Font_PrintfAligned(500,325,1,"EARN ALL FOUR BADGES");
        Font_PrintfAligned(500,352,1,"TO CHALLENGE DRAKE");
    }
    Font_SetEnvColor(255,240,204,255);
    Font_Printf(20,450,celebration&&champion?"CONGRATULATIONS!":"COLLECTION");
    Font_Printf(410,450,"A / B  Return to map");
    Font_EndDraw();
}
