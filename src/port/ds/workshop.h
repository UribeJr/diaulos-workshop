#ifndef DIAULOS_WORKSHOP_H
#define DIAULOS_WORKSHOP_H
#include <stdint.h>
#include <string.h>
enum { WS_SLOTS=6, WS_FIELDS=24, WS_ROW=24 };
/* Input: species, level, item, four moves, packed DVs, five Stat Exp values,
   happiness, 10 ASCII nickname characters. Species 0 is an empty slot. */
static inline int ws_valid(const int *v) {
    if (v[0]<1 || v[0]>251 || v[1]<1 || v[1]>100 || v[2]<0 || v[2]>250) return 0;
    if (v[3]<1 || v[7]<0 || v[7]>65535 || v[13]<0 || v[13]>255) return 0;
    for (int i=3;i<7;i++) {
        if (v[i]<0 || v[i]>251) return 0;
        if (v[i]) for(int j=3;j<i;j++) if(v[j]==v[i]) return 0;
    }
    for (int i=8;i<13;i++) if(v[i]<0 || v[i]>65535) return 0;
    for (int i=14;i<24;i++) if (v[i] && !(v[i]>=32 && v[i]<=90)) return 0;
    return 1;
}
static inline void ws_row(const int *v, uint8_t out[WS_ROW]) {
    memset(out,0,WS_ROW);
    out[0]=(uint8_t)v[1]; out[1]=(uint8_t)v[0]; out[2]=(uint8_t)v[2];
    for(int i=0;i<4;i++) out[4+i]=(uint8_t)v[3+i];
    out[9]=(uint8_t)v[13];
    for(int i=0;i<5;i++){out[10+i*2]=(uint8_t)(v[8+i]>>8);out[11+i*2]=(uint8_t)v[8+i];}
    out[20]=(uint8_t)(v[7]>>8);out[21]=(uint8_t)v[7];
}
#endif
