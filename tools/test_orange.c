#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "ds/orange.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static char save[1024];
const char* Port_FlashFilePath(void){return save;}
void* main_pool_alloc(uint32_t n,int side){(void)side;return malloc(n);}
int main_pool_try_free(void*p){free(p);return 1;}
int Port_MoveIsLegal(int sp,int move,int level){return sp>0&&move>0&&level==50;}
uint8_t* ResourceManager_LoadTrainerImage(uint8_t* d,int id,int expr){
    (void)expr; assert(id==49); if(!d)d=malloc(0x2008); memset(d,0x12,0x2008);return d;
}
int main(void){
    char dir[]="/tmp/orange-test.XXXXXX", side[1040];
    assert(mkdtemp(dir));snprintf(save,sizeof(save),"%s/game.flash",dir);
    snprintf(side,sizeof(side),"%s.orange",save);
    assert(DiaulosDsOrangeLoad(save)==0);
    assert(DiaulosDsOrangePortraitPixel(0,10,10)!=DiaulosDsOrangePortraitPixel(4,10,10));
    assert(DiaulosDsOrangePortraitPixel(-1,0,0)==0);
    assert(!DiaulosDsOrangeEnter());
    DiaulosDsOrangeRequest(1);assert(DiaulosDsOrangeEnter());
    assert(DiaulosDsOrangeVisible(1,5)&&!DiaulosDsOrangeVisible(1,6)&&!DiaulosDsOrangeVisible(3,5));
    assert(!DiaulosDsOrangeWin(6));
    assert(DiaulosDsOrangeTableId(3,5)==-1);
    uint8_t* prior=NULL;
    for(int i=0;i<5;i++){
        assert(DiaulosDsOrangeVisible(1,5+i));
        int id=DiaulosDsOrangeTableId(0x300,5+i);
        assert(id==DS_ORANGE_FIRST_TABLE+i);
        uint8_t*t=DiaulosDsOrangeTable(id);
        assert(t&&t[0]==1&&t[4+4]==6&&t[4+0x98]==0xff);
        assert(!strcmp(DiaulosDsOrangeText(42,t[5]-1),DiaulosDsOrangeTrainer(i)));
        assert(DiaulosDsOrangeTextCount(t[7]+76)==40);
        int pictureId=-1, expr=-1;
        assert(sscanf(DiaulosDsOrangeText(t[7]+76,0),"<FACE,%d,%d>",&pictureId,&expr)==2);
        assert(pictureId==68+i&&expr==0);
        int handled=0;
        uint8_t*pic=DiaulosDsOrangePicture(NULL,pictureId,expr,&handled);
        assert(handled&&pic&&pic[0]==0x12);
        if(prior){assert(memcmp(prior,pic,0x2008));free(prior);}
        prior=pic;free(t);
        assert(DiaulosDsOrangeWin(5+i));
        assert(DiaulosDsOrangeProgress()==i+1);
        assert(DiaulosDsOrangeLoad(save)==i+1);
        DiaulosDsOrangeLeave();assert(!DiaulosDsOrangeActive());
        assert(DiaulosDsOrangeEnter());
        assert(DiaulosDsOrangeProgress()==i+1);
    }
    free(prior);
    assert(!DiaulosDsOrangeVisible(1,10));
    assert(DiaulosDsOrangeWin(5)&&DiaulosDsOrangeProgress()==5);
    DiaulosDsOrangeRequest(0);assert(!DiaulosDsOrangeEnter());
    assert(DiaulosDsOrangeTableId(0x300,5)==-1);
    assert(!DiaulosDsOrangeText(42,209));
    assert(access(save,F_OK)==-1); // no native save created or changed
    unlink(side);rmdir(dir);
    puts("Orange Islands staged unlocks, roster/name/portrait format, save isolation, resume and disabled mode passed");
}
