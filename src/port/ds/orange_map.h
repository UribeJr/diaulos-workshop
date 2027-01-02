// Shared geometry for the Orange League's independent native map and host QA.
#ifndef DIAULOS_ORANGE_MAP_H
#define DIAULOS_ORANGE_MAP_H
#include <stdint.h>
typedef struct { int x,y; const char* name; const char* badge; const char* challenge; } OrangeMapNode;
static const OrangeMapNode kOrangeMapNodes[5] = {
    {105,300,"MIKAN","CORAL-EYE BADGE","Water and precision"},
    {235,230,"NAVEL","SEA RUBY BADGE","Strength and endurance"},
    {335,330,"TROVITA","SPIKE SHELL BADGE","Type mastery"},
    {425,190,"KUMQUAT","JADE STAR BADGE","Teamwork"},
    {535,105,"PUMMELO","ORANGE LEAGUE CUP","Champion challenge"},
};
// Only cleared stages and the current challenge are navigable.
static inline int OrangeMapTarget(int stage,int progress,unsigned buttons) {
    if (stage < 0 || stage >= 5) return 0;
    int step=(buttons & (0x800|0x100))?1:(buttons&(0x400|0x200))?-1:0;
    int next=stage+step;
    return next>=0&&next<5&&next<=progress?next:stage;
}
static inline int OrangeMapState(int stage,int progress) {
    return stage<progress?2:stage==progress?1:0; // cleared / available / locked
}
// ROM-like raw textures use big endian pixels, with alternating row words swapped.
static inline void OrangeMapStoreTilePixel(uint8_t* out,int tile,int x,int y,uint16_t pixel) {
    unsigned offset=(unsigned)(tile*512 + (y*16+((y&1)?x^2:x))*2);
    out[offset]=(uint8_t)(pixel>>8);out[offset+1]=(uint8_t)pixel;
}
#endif
