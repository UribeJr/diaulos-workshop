#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ds/orange_map.h"
int main(void) {
    for(int progress=0;progress<=5;progress++) {
        for(int stage=0;stage<5;stage++) {
            int status=OrangeMapState(stage,progress);
            assert(status==(stage<progress?2:stage==progress?1:0));
            if(stage>progress)continue;
            int next=stage<4&&stage<progress?stage+1:stage;
            int prev=stage>0?stage-1:stage;
            assert(OrangeMapTarget(stage,progress,0x100)==next);
            assert(OrangeMapTarget(stage,progress,0x800)==next);
            assert(OrangeMapTarget(stage,progress,0x200)==prev);
            assert(OrangeMapTarget(stage,progress,0x400)==prev);
            assert(OrangeMapTarget(stage,progress,0)==stage);
            assert(kOrangeMapNodes[stage].x>47&&kOrangeMapNodes[stage].x<593);
            assert(kOrangeMapNodes[stage].y>80&&kOrangeMapNodes[stage].y+42<385);
        }
    }
    uint8_t map[1024]={0};
    OrangeMapStoreTilePixel(map,0,0,0,0xF801);
    assert(map[0]==0xF8&&map[1]==1);
    OrangeMapStoreTilePixel(map,0,0,1,0x07C1);
    assert(map[36]==7&&map[37]==0xC1);
    OrangeMapStoreTilePixel(map,1,15,15,0xffff);
    assert(map[1018]==255&&map[1019]==255);
    puts("Orange native map route, lock/replay states, screen margins and RGBA16 layout passed");
}
