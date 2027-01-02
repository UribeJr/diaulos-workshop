#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "../src/port/ds/tower.h"
static char save[512];
const char* Port_FlashFilePath(void) { return save; }
int main(void) {
    char dir[] = "/tmp/tower-test.XXXXXX", fpath[600];
    assert(mkdtemp(dir));
    snprintf(save,sizeof(save),"%s/game.flash",dir);
    assert(DsTowerValidLevel(25) && DsTowerValidLevel(100) && !DsTowerValidLevel(51));
    assert(DsTowerBoss(1)==-1 && DsTowerBoss(5)==0 && DsTowerBoss(50)==9 && DsTowerBoss(55)==0);
    assert(DsTowerTier(1)==0 && DsTowerTier(31)==3);
    DsTowerRecord r;
    assert(DiaulosDsTowerLoad(save,50,&r) && r.streak==0);
    DiaulosDsTowerRequest(50); assert(DiaulosDsTowerBegin()==50);
    for(int i=1;i<=50;i++) {
        assert(DiaulosDsTowerFloor()==i);
        assert(DiaulosDsTowerIndex()==(i-1)%8);
        assert(DiaulosDsTowerBlockStart()==((i-1)/8)*8);
        assert(DiaulosDsTowerResult(i%2?0:4));
        DiaulosDsTowerAdvance();
    }
    DiaulosDsTowerEnd();
    assert(DiaulosDsTowerLoad(save,50,&r) && r.streak==50 && r.best==50 && r.wins==50);
    assert(DiaulosDsTowerLoad(save,25,&r) && r.streak==0);
    DiaulosDsTowerRequest(50); assert(DiaulosDsTowerBegin()==50 && DiaulosDsTowerFloor()==51);
    unsigned seed=DiaulosDsTowerSeed();
    assert(!DiaulosDsTowerResult(1));
    assert(DiaulosDsTowerSeed()==seed); // postbattle still references the same roster
    DiaulosDsTowerEnd();
    assert(DiaulosDsTowerLoad(save,50,&r) && r.streak==0 && r.best==50 && r.losses==1);
    DiaulosDsTowerRequest(50); assert(DiaulosDsTowerBegin()==50 && DiaulosDsTowerFloor()==1 && DiaulosDsTowerSeed()==seed+1);
    DiaulosDsTowerEnd();
    assert(access(save,F_OK)!=0); // native flash was never created or touched
    snprintf(fpath,sizeof(fpath),"%s.tower-50",save);
    FILE* f=fopen(fpath,"w"); assert(f); fputs("corrupt",f); fclose(f);
    assert(!DiaulosDsTowerLoad(save,50,&r));
    DiaulosDsTowerRequest(50); assert(!DiaulosDsTowerBegin());
    unlink(fpath); rmdir(dir);
    puts("Tower persistence, floor progression, boss order, brackets and failure checks passed");
    return 0;
}
