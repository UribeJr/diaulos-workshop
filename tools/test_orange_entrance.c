#include "ds/orange_entrance.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    assert(OrangeEntranceInput(ORANGE_VIEW_MAP,1,1,0x8000)==ORANGE_ACTION_ENTER_ISLAND);
    assert(OrangeEntranceInput(ORANGE_VIEW_ENTRANCE,1,1,0x8000)==ORANGE_ACTION_CHALLENGE);
    assert(OrangeEntranceInput(ORANGE_VIEW_ENTRANCE,1,1,0x4000)==ORANGE_ACTION_BACK_MAP);
    assert(OrangeEntranceInput(ORANGE_VIEW_MAP,1,1,0x4000)==ORANGE_ACTION_EXIT);
    assert(OrangeEntranceInput(ORANGE_VIEW_MAP,0,1,0x8000)==ORANGE_ACTION_NONE);
    assert(OrangeEntranceInput(ORANGE_VIEW_ENTRANCE,0,1,0x8000)==ORANGE_ACTION_NONE);
    assert(OrangeEntranceInput(ORANGE_VIEW_ENTRANCE,1,1,0x100)==ORANGE_ACTION_NONE);
    assert(OrangeEntranceInput(ORANGE_VIEW_MAP,1,1,0x20)==ORANGE_ACTION_TROPHY);
    assert(OrangeEntranceInput(ORANGE_VIEW_MAP,1,1,0x8)==ORANGE_ACTION_TROPHY);
    assert(OrangeEntranceInput(ORANGE_VIEW_MAP,1,0,0x20)==ORANGE_ACTION_NONE);
    assert(OrangeEntranceInput(ORANGE_VIEW_TROPHY,1,1,0x4000)==ORANGE_ACTION_BACK_MAP);
    assert(OrangeEntranceInput(ORANGE_VIEW_TROPHY,1,1,0x8000)==ORANGE_ACTION_BACK_MAP);
    assert(OrangeEntranceInput(ORANGE_VIEW_TROPHY,1,1,0x100)==ORANGE_ACTION_NONE);
    assert(OrangeEntranceInput(ORANGE_VIEW_ENTRANCE,1,1,0xC000)==ORANGE_ACTION_BACK_MAP);
    for(int stage=0;stage<5;stage++){
        for(int y=0;y<240;y++)for(int x=0;x<320;x++)
            assert(OrangeEntranceCropIndex(stage,x,y)<76800);
        if(stage)
            assert(OrangeEntranceCropIndex(stage,160,150)!=OrangeEntranceCropIndex(stage-1,160,150));
        assert(OrangeEntranceCropIndex(stage,0,0)==OrangeEntranceCropIndex(stage,1,1));
    }
    assert(OrangeEntranceCardX(1,0)==230);
    for(int i=0;i<3;i++){int x=OrangeEntranceCardX(3,i);assert(x>=0&&x+196<=640);}
    uint8_t raw[0x2008]; memset(raw,0,sizeof(raw));
    raw[8]=0xf8;raw[9]=0x01;
    unsigned pos=8+2*(64+(5^2));
    raw[pos]=0x07;raw[pos+1]=0xc1;
    assert(OrangeEntranceReadPortraitPixel(raw,0,0)==0xf801);
    assert(OrangeEntranceReadPortraitPixel(raw,5,1)==0x07c1);
    assert(OrangeEntranceReadPortraitPixel(NULL,0,0)==0);
    assert(OrangeEntranceReadPortraitPixel(raw,64,0)==0);
    puts("Orange entrance input, trophy routing, five bounded zoom crops, card layout, ROM portrait RGBA16 decode passed");
}
