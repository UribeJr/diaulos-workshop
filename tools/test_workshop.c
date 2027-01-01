#include <assert.h>
#include "../src/port/ds/workshop.h"
int main(void) {
 int v[WS_FIELDS]={25,50,0x92,85,98,86,0,0xFAAA,65535,100,256,65535,32768,255,'P','I','K','A'};
 uint8_t r[WS_ROW];
 assert(ws_valid(v));
 ws_row(v,r);
 assert(r[0]==50&&r[1]==25&&r[2]==0x92&&r[4]==85&&r[7]==0);
 assert(r[10]==0xFF&&r[11]==0xFF&&r[12]==0&&r[13]==100&&r[14]==1&&r[15]==0);
 assert(r[20]==0xFA&&r[21]==0xAA&&r[9]==255);
 v[4]=85;assert(!ws_valid(v));v[4]=98;
 v[1]=101;assert(!ws_valid(v));v[1]=50;
 v[8]=65536;assert(!ws_valid(v));v[8]=65535;
 v[0]=252;assert(!ws_valid(v));v[0]=25;
 v[3]=0;assert(!ws_valid(v));v[3]=85;
 v[14]=1000;assert(!ws_valid(v));
 return 0;
}
