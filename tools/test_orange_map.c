#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ds/orange_map.h"
#include "ds/orange_map_art.inc"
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
    assert(sizeof(kOrangeMapTiles)/sizeof(kOrangeMapTiles[0])==320*240);
    int green=0,blue=0,light=0;
    for(unsigned i=0;i<320*240;++i) {
        uint16_t v=kOrangeMapTiles[i];
        assert(v&1);
        int r=(v>>11)&31,g=(v>>6)&31,b=(v>>1)&31;
        green+=g>r&&g>b; blue+=b>g&&b>r; light+=r>18&&g>18&&b>18;
    }
    assert(green>1000&&blue>10000&&light>1000); // five colorful islands, not an empty ocean fallback
    uint8_t map[1024]={0};
    OrangeMapStoreTilePixel(map,0,0,0,0xF801);
    assert(map[0]==0xF8&&map[1]==1);
    OrangeMapStoreTilePixel(map,0,0,1,0x07C1);
    assert(map[36]==7&&map[37]==0xC1);
    OrangeMapStoreTilePixel(map,1,15,15,0xffff);
    assert(map[1018]==255&&map[1019]==255);
    puts("Orange native map route, lock/replay states, screen margins and RGBA16 layout passed");
}
