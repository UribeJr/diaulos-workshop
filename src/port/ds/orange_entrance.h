// Pure native entrance navigation and island-crop geometry, testable without a ROM.
#ifndef DIAULOS_ORANGE_ENTRANCE_H
#define DIAULOS_ORANGE_ENTRANCE_H
#include "ds/orange_map.h"
typedef enum { ORANGE_VIEW_MAP, ORANGE_VIEW_ENTRANCE, ORANGE_VIEW_TROPHY } OrangeView;
typedef enum {
    ORANGE_ACTION_NONE, ORANGE_ACTION_ENTER_ISLAND, ORANGE_ACTION_CHALLENGE,
    ORANGE_ACTION_BACK_MAP, ORANGE_ACTION_EXIT, ORANGE_ACTION_TROPHY
} OrangeEntranceAction;
static inline OrangeEntranceAction OrangeEntranceInput(OrangeView view, int unlocked, int trophyEnabled,
                                                       unsigned pressed) {
    if (view==ORANGE_VIEW_ENTRANCE) {
        if (pressed&0x4000) return ORANGE_ACTION_BACK_MAP;
        if (unlocked&&(pressed&0x8000)) return ORANGE_ACTION_CHALLENGE;
        return ORANGE_ACTION_NONE;
    }
    if (view==ORANGE_VIEW_TROPHY) {
        if (pressed&(0x8000|0x4000)) return ORANGE_ACTION_BACK_MAP;
        return ORANGE_ACTION_NONE;
    }
    if (pressed&0x4000) return ORANGE_ACTION_EXIT;
    if (trophyEnabled&&(pressed&(0x0020|0x0008))) return ORANGE_ACTION_TROPHY; // L or C-Up
    if (unlocked&&(pressed&0x8000)) return ORANGE_ACTION_ENTER_ISLAND;
    return ORANGE_ACTION_NONE;
}
static inline int OrangeEntranceClamp(int x,int lo,int hi) {
    return x<lo?lo:x>hi?hi:x;
}
// Magnify a 160x120 source crop from the archived 320x240 image, selected
// around the exact corresponding map node, with bounds clamped to the image.
static inline unsigned OrangeEntranceCropIndex(int stage,int x,int y) {
    if(stage<0||stage>=5||x<0||x>=320||y<0||y>=240)return 0;
    int px=OrangeEntranceClamp(kOrangeMapNodes[stage].x/2-80,0,160)+x/2;
    int py=OrangeEntranceClamp(kOrangeMapNodes[stage].y/2-38,0,120)+y/2;
    return (unsigned)(((py/16)*20+px/16)*256+(py%16)*16+px%16);
}
static inline int OrangeEntranceCardX(int count,int index) {
    return count==1?230:16+204*index;
}
static inline uint16_t OrangeEntranceReadPortraitPixel(const uint8_t* picture,int x,int y) {
    if(!picture||x<0||y<0||x>=64||y>=64)return 0;
    // Existing ROM texture payload: 8-byte host-decoded header, raw RGBA5551,
    // alternate rows word-swapped. No copyrighted artwork is bundled.
    unsigned at=(unsigned)(8+(y*64+((y&1)?x^2:x))*2);
    return (uint16_t)((picture[at]<<8)|picture[at+1]);
}
#endif
