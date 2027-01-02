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
int Port_MoveIsLegal(int sp,int move,int level){return sp>0&&sp<=251&&move>0&&move<=251&&move!=57&&level==50;}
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
    for(int stage=0;stage<5;stage++){
        int opaque=0,transparent=0;
        for(int y=0;y<DS_ORANGE_BADGE_SIZE;y++)for(int x=0;x<DS_ORANGE_BADGE_SIZE;x++){
            uint32_t px=DiaulosDsOrangeBadgePixel(stage,x,y);
            opaque+=(px&255)>127;transparent+=(px&255)==0;
        }
        assert(opaque>150&&transparent>150);
        assert(DiaulosDsOrangeBadgePixel(stage,-1,0)==0);
    }
    assert(DiaulosDsOrangeBadgePixel(5,0,0)==0);
    assert(DiaulosDsOrangeTrophyPixel(-1,0)==0);
    int trophyOpaque=0;
    for(int y=0;y<DS_ORANGE_TROPHY_SIZE;y++)for(int x=0;x<DS_ORANGE_TROPHY_SIZE;x++)
        trophyOpaque+=(DiaulosDsOrangeTrophyPixel(x,y)&255)>127;
    assert(trophyOpaque>1000);
    assert(!DiaulosDsOrangeTakeTrophyCelebration());
    assert(!DiaulosDsOrangeEnter());
    DiaulosDsOrangeRequest(1);assert(DiaulosDsOrangeEnter());
    assert(DiaulosDsOrangeVisible(1,5)&&!DiaulosDsOrangeVisible(1,6)&&!DiaulosDsOrangeVisible(3,5));
    assert(!DiaulosDsOrangeBeginIsland(6));
    assert(!DiaulosDsOrangeWin(6,0));
    assert(DiaulosDsOrangeBattleCount(4)==0&&DiaulosDsOrangeBattleCount(10)==0);
    assert(DiaulosDsOrangeTableId(3,5)==-1);
    uint8_t* prior=NULL;
    for(int i=0;i<5;i++){
        assert(DiaulosDsOrangeVisible(1,5+i));
        int id=DiaulosDsOrangeTableId(0x300,5+i);
        assert(id==DS_ORANGE_FIRST_TABLE+i);
        uint8_t*t=DiaulosDsOrangeTable(id);
        int count=i<4?3:1;
        assert(DiaulosDsOrangeBattleCount(5+i)==count);
        assert(t&&t[0]==count&&t[4+count*0x98]==0xff);
        assert(DiaulosDsOrangeBeginIsland(5+i));
        if(i<4)assert(!DiaulosDsOrangeWin(5+i,2)); // Cannot award boss before prelims.
        for(int row=0;row<count;row++){
            uint8_t*r=t+4+row*0x98;
            assert(r[4]==6);
            const char* name=DiaulosDsOrangeText(42,r[1]-1);
            assert(name&&*name);
            assert(DiaulosDsOrangeTextCount(r[3]+76)==40);
            int pictureId=-1,expr=-1;
            assert(sscanf(DiaulosDsOrangeText(r[3]+76,0),"<FACE,%d,%d>",&pictureId,&expr)==2);
            for(int j=0;j<6;j++){
                uint8_t*m=r+8+j*24;
                assert(m[0]==50&&m[1]>0&&m[1]<=251&&m[4]!=0);
                for(int k=0;k<4;k++)if(m[4+k])assert(Port_MoveIsLegal(m[1],m[4+k],50));
            }
            assert(DiaulosDsOrangeIsBoss(5+i,row)==(row==count-1));
            if(row<count-1){
                assert(strcmp(name,DiaulosDsOrangeTrainer(i))&&pictureId<68);
                int handled=1;
                assert(!DiaulosDsOrangePicture(NULL,pictureId,expr,&handled)&&!handled);
                const char* win=DiaulosDsOrangeText(r[3]+76,28);
                assert(strstr(win,"next opponent")&&!strstr(win,"Badge"));
                assert(DiaulosDsOrangeWin(5+i,row));
                assert(DiaulosDsOrangeProgress()==i&&DiaulosDsOrangeLoad(save)==i);
                if(row==0){
                    // Reopening before the boss does not resume a partial gauntlet or
                    // skip its first opponent; all prior earned badges survive.
                    DiaulosDsOrangeLeave();assert(DiaulosDsOrangeEnter());
                    assert(DiaulosDsOrangeProgress()==i);
                    assert(DiaulosDsOrangeBeginIsland(5+i));
                    assert(!DiaulosDsOrangeWin(5+i,1));
                    assert(DiaulosDsOrangeWin(5+i,0));
                }
            }else{
                assert(!strcmp(name,DiaulosDsOrangeTrainer(i))&&pictureId==68+i&&expr==0);
                int handled=0;
                uint8_t*pic=DiaulosDsOrangePicture(NULL,pictureId,expr,&handled);
                assert(handled&&pic&&pic[0]==0x12);
                if(prior){assert(memcmp(prior,pic,0x2008));free(prior);}
                prior=pic;
                assert(DiaulosDsOrangeWin(5+i,row));
            }
        }
        free(t);
        assert(DiaulosDsOrangeProgress()==i+1);
        assert(DiaulosDsOrangeLoad(save)==i+1);
        assert(DiaulosDsOrangeTakeTrophyCelebration()==(i==4));
        assert(!DiaulosDsOrangeTakeTrophyCelebration());
        DiaulosDsOrangeLeave();assert(!DiaulosDsOrangeActive());
        assert(DiaulosDsOrangeEnter());
        assert(DiaulosDsOrangeProgress()==i+1);
    }
    free(prior);
    assert(!DiaulosDsOrangeVisible(1,10));
    assert(DiaulosDsOrangeBeginIsland(5));
    assert(DiaulosDsOrangeWin(5,0)&&DiaulosDsOrangeWin(5,1)&&DiaulosDsOrangeWin(5,2));
    assert(DiaulosDsOrangeProgress()==5&&DiaulosDsOrangeLoad(save)==5);
    assert(!DiaulosDsOrangeTakeTrophyCelebration());
    assert(DiaulosDsOrangeBeginIsland(9)&&DiaulosDsOrangeWin(9,0));
    assert(!DiaulosDsOrangeTakeTrophyCelebration()); // no repeated award on replay
    DiaulosDsOrangeRequest(0);assert(!DiaulosDsOrangeEnter());
    assert(DiaulosDsOrangeTableId(0x300,5)==-1);
    assert(!DiaulosDsOrangeText(42,209));
    assert(access(save,F_OK)==-1); // no native save created or changed
    unlink(side);rmdir(dir);
    puts("Orange Islands 13 native battles, sequential boss gating, row/text/portraits, legal-move filtering, save isolation, retry/resume, replay passed");
}
