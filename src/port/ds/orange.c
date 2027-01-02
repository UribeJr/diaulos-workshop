// Orange Crew campaign data. Original map and attributed anime headshot crops; no game ROM.
#include "ds/orange.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
extern const char* Port_FlashFilePath(void);
extern void* main_pool_alloc(uint32_t size, int direction);
extern int main_pool_try_free(void* ptr);
extern uint8_t* ResourceManager_LoadTrainerImage(uint8_t*,int,int);

#define ROW 0x98
#define MON 24
#define FIRST_NAME 210
#define FIRST_GROUP 250
#define FIRST_PRELIM_GROUP 230
#define FIRST_PRELIM_NAME 215
#define PRELIM_COUNT 8
#define FIRST_PICTURE 68
#define PICTURE_BYTES 0x2008
#define FRAME 3
#define N 58
#define CLASS_LEADER 201
#define CLASS_CHAMPION 202
static int enabled,active,cleared,trophyCelebration;
static int runGym=-1,wonRows;
static int mapTextIds[DS_ORANGE_STAGES];
static char sidecar[4096];
static const char* islands[]={"MIKAN ISLAND","NAVEL ISLAND","TROVITA ISLAND","KUMQUAT ISLAND","PUMMELO ISLAND"};
static const char names[][12]={"CISSY","DANNY","RUDY","LUANA","DRAKE"};
static const char* greeting[]={"Welcome to Mikan! Show me your precision.","Navel Island tests strength and endurance.","Let's see your type mastery!","Your teamwork is the real challenge.","The Orange League awaits its champion!"};
static const char* victory[]={"You earned the Coral-Eye Badge!","The Sea Ruby Badge is yours!","Take the Spike Shell Badge.","You've earned the Jade Star Badge!","You're the Orange League Champion!"};
static const char* defeat[]={"Practice precision and return.","Don't give up on the climb!","Try a different matchup.","Teamwork takes practice.","A champion learns from defeat."};
const char* DiaulosDsOrangeIsland(int i){return i>=0&&i<DS_ORANGE_STAGES?islands[i]:"";}
const char* DiaulosDsOrangeTrainer(int i){return i>=0&&i<DS_ORANGE_STAGES?names[i]:"";}
static int Path(char* dest,size_t n,const char* save){
    if(!save||!*save)return 0;
    int len=snprintf(dest,n,"%s.orange",save);
    return len>=0&&(size_t)len<n;
}
int DiaulosDsOrangeLoad(const char* save){
    char path[4096], extra; int value;
    if(!Path(path,sizeof(path),save))return -1;
    FILE* f=fopen(path,"r");
    if(!f)return errno==ENOENT?0:-1;
    int ok=fscanf(f,"orange1 %d %c",&value,&extra)==1;
    fclose(f);
    return ok&&value>=0&&value<=DS_ORANGE_STAGES?value:-1;
}
static int Save(int n){
    char temp[4110];
    int len=snprintf(temp,sizeof(temp),"%s.tmp",sidecar);
    if(len<0||(size_t)len>=sizeof(temp))return 0;
    FILE* f=fopen(temp,"w"); if(!f)return 0;
    int ok=fprintf(f,"orange1 %d\n",n)>0;
    if(fflush(f)||fsync(fileno(f)))ok=0;
    if(fclose(f))ok=0;
    if(ok&&rename(temp,sidecar)==0)return 1;
    unlink(temp);return 0;
}
void DiaulosDsOrangeRequest(int n){enabled=n!=0;active=0;runGym=-1;wonRows=0;trophyCelebration=0;}
int DiaulosDsOrangeRequested(void){return enabled;}
int DiaulosDsOrangeEnter(void){
    active=0;runGym=-1;wonRows=0;trophyCelebration=0;
    if(!enabled||!Path(sidecar,sizeof(sidecar),Port_FlashFilePath()))return 0;
    cleared=DiaulosDsOrangeLoad(Port_FlashFilePath());
    if(cleared<0)return 0;
    for(int i=0;i<DS_ORANGE_STAGES;i++)mapTextIds[i]=-1;
    active=1;return 1;
}
void DiaulosDsOrangeLeave(void){active=0;runGym=-1;wonRows=0;trophyCelebration=0;}
int DiaulosDsOrangeActive(void){return active;}
int DiaulosDsOrangeTakeTrophyCelebration(void){int flag=active?trophyCelebration:0;trophyCelebration=0;return flag;}
int DiaulosDsOrangeProgress(void){return active?cleared:0;}
int DiaulosDsOrangeVisible(int menu,int gym){
    int i=gym-DS_ORANGE_FIRST_ROOM;
    return active&&menu==1&&i>=0&&i<DS_ORANGE_STAGES&&i<=cleared;
}
int DiaulosDsOrangeBattleCount(int gym){
    int i=gym-DS_ORANGE_FIRST_ROOM;
    return i>=0&&i<DS_ORANGE_STAGES?(i==4?1:3):0;
}
int DiaulosDsOrangeIsBoss(int gym,int battleIndex){
    int count=DiaulosDsOrangeBattleCount(gym);
    return count>0&&battleIndex==count-1;
}
int DiaulosDsOrangeBeginIsland(int gym){
    if(!DiaulosDsOrangeVisible(1,gym))return 0;
    runGym=gym;
    wonRows=0;
    return 1;
}
int DiaulosDsOrangeWin(int gym,int battleIndex){
    int i=gym-DS_ORANGE_FIRST_ROOM;
    if(!active||i<0||i>=DS_ORANGE_STAGES||i>cleared||
       battleIndex<0||battleIndex>=DiaulosDsOrangeBattleCount(gym)||
       runGym!=gym||wonRows!=battleIndex)return 0;
    // A gauntlet's first two trainers are ordinary native battles, not badges.
    // Exiting or losing before the boss leaves the sidecar unchanged.
    if(!DiaulosDsOrangeIsBoss(gym,battleIndex)){wonRows++;return 1;}
    if(i==cleared){
        if(!Save(cleared+1))return 0;
        cleared++;
        if(i==DS_ORANGE_STAGES-1)trophyCelebration=1;
    }
    wonRows++;
    return 1;
}
int DiaulosDsOrangeTableId(int code,int gym){
    int i=gym-DS_ORANGE_FIRST_ROOM;
    return active&&code==0x300&&i>=0&&i<DS_ORANGE_STAGES?DS_ORANGE_FIRST_TABLE+i:-1;
}
typedef struct {uint8_t species,moves[4];} Mon;
// The four island leaders use anime-inspired type themes, not copied rental tables.
// Drake uses the six Pokémon he brought in the Orange League finals.
static const Mon teams[DS_ORANGE_STAGES][6]={
    {{117,{57,58,240,97}},{9,{57,58,89,229}},{55,{57,94,58,109}},{121,{57,94,105,85}},{91,{57,58,182,191}},{230,{57,58,240,108}}},
    {{31,{89,58,34,92}},{68,{238,157,89,156}},{76,{89,157,120,111}},{123,{17,14,163,104}},{142,{17,157,89,36}},{87,{57,58,34,156}}},
    {{25,{85,86,98,104}},{103,{94,79,76,95}},{121,{57,94,105,85}},{38,{53,109,92,98}},{107,{7,8,9,68}},{18,{17,98,18,104}}},
    {{65,{94,105,86,115}},{105,{125,89,157,14}},{97,{94,95,138,115}},{51,{89,157,163,92}},{196,{94,234,129,115}},{197,{109,185,92,156}}},
    {{149,{225,58,85,89}},{6,{53,17,89,163}},{94,{247,95,138,85}},{95,{88,89,20,103}},{132,{144,0,0,0}},{125,{85,8,86,67}}}
};
// First four islands each have two independent themed trainers before the
// leader. Class numbers are native file 0x29 entries plus 1. Portrait IDs and
// valid expressions are verified from the shipped translation/en.csv face tags:
// fisher 60/2 (T09D), sailor 12/2 (T099), skier 55/2 (T060), black belt 28/2
// (T058), firebreather 19/0 (T07E), guitarist 16/2 (T098), medium 5/0
// (T055), sage 22/0 (T056). The user's ROM supplies these assets at runtime.
typedef struct {
    const char name[12];
    uint8_t cls,face,expression;
    const char* intro;
    Mon team[6];
} Prelim;
static const Prelim prelims[PRELIM_COUNT]={
    {"KAI",21,60,2,"These waters teach patience.",
     {{118,{57,64,97,30}},{72,{57,51,35,109}},{60,{57,95,54,3}},{98,{57,11,106,12}},{90,{57,58,48,110}},{116,{55,108,43,97}}}},
    {"REED",28,12,2,"Prove your sea legs before Cissy!",
     {{119,{57,58,64,97}},{73,{57,58,92,109}},{99,{57,152,163,106}},{62,{57,95, 66,58}},{171,{57,85,86,48}},{184,{57,205,111,113}}}},
    {"SKYE",16,55,2,"The slopes are a chilly challenge!",
     {{220,{181,36,89,58}},{86,{57,62,29,156}},{90,{57,58,48,110}},{124,{58,94,142,8}},{215,{185,154,14,97}},{131,{57,58,34,47}}}},
    {"TARO",9,28,2,"Endurance is the key to Navel.",
     {{66,{2,67,116,43}},{56,{2,67,154,103}},{74,{88,89,33,111}},{214,{179,68,89,203}},{106,{24,26,136,96}},{67,{67,238,157,116}}}},
    {"EMBER",26,19,0,"Let the flame test your resolve!",
     {{37,{52,98,109,46}},{58,{52,44,36,46}},{77,{52,23,83,36}},{218,{52,106,88,105}},{126,{53,7,109,108}},{156,{52,98,108,172}}}},
    {"AMP",10,16,2,"Electric rhythm! Keep up!",
     {{81,{84,49,86,48}},{100,{84,49,103,120}},{25,{84,98,86,104}},{179,{84,86,33,113}},{125,{85,9,98,103}},{181,{85,86,113,9}}}},
    {"MIRA",1,5,0,"Can your team see past illusions?",
     {{92,{101,95,109,122}},{96,{93,95,50,29}},{200,{186,109,60,101}},{93,{101,95,109,138}},{202,{68,243,194,219}},{178,{94,109,101,98}}}},
    {"REN",29,22,0,"Focus and adapt. Luana awaits!",
     {{122,{93,112,113,115}},{79,{93,55,50,133}},{177,{93,64,109,101}},{64,{94,105,50,115}},{203,{93,23,97,60}},{103,{94,79,76,95}}}}
};
static void Put16(uint8_t* p,unsigned n){p[0]=n>>8;p[1]=n&255;}
extern int Port_MoveIsLegal(int species,int move,int level);
static void FillMon(uint8_t* m,const Mon* src,int island,int rank,int boss){
    m[0]=50;m[1]=src->species;
    int count=0;
    for(int k=0;k<4;k++){
        int move=src->moves[k];
        if(move&&Port_MoveIsLegal(m[1],move,50))m[4+count++]=move;
    }
    // A missing/unsupported candidate never becomes an illegal move.
    // Fill a legal fallback if needed, retaining Ditto's single Transform.
    if(!count){
        static const int fallback[]={144,33,1,10,98,55,52,84,93,88,67,154};
        for(unsigned k=0;k<sizeof(fallback)/sizeof(*fallback)&&!count;k++)
            if(Port_MoveIsLegal(m[1],fallback[k],50))
                m[4+count++]=fallback[k];
        for(int move=1;move<=251&&!count;move++)
            if(Port_MoveIsLegal(m[1],move,50))m[4+count++]=move;
    }
    m[9]=128;
    for(int s=0;s<5;s++)Put16(m+10+s*2,boss?8000+island*5500:2500+island*3000+rank*1800);
    Put16(m+20,boss?0x5555+island*0x1111:0x3333+island*0x1111+rank*0x1111);
}
uint8_t* DiaulosDsOrangeTable(int file){
    int i=file-DS_ORANGE_FIRST_TABLE;
    if(!active||i<0||i>=DS_ORANGE_STAGES)return NULL;
    int count=DiaulosDsOrangeBattleCount(DS_ORANGE_FIRST_ROOM+i);
    uint8_t* table=main_pool_alloc(4+ROW*(count+1),0);
    if(!table)return NULL;
    memset(table,0,4+ROW*count);
    memset(table+4+ROW*count,255,ROW);
    table[0]=count;
    for(int battle=0;battle<count;battle++){
        uint8_t* r=table+4+battle*ROW;
        int boss=battle==count-1, n=i*2+battle;
        const Mon* team;
        if(boss){
            r[0]=i==4?CLASS_CHAMPION:CLASS_LEADER;r[1]=FIRST_NAME+i;r[2]=i==4?175:2;r[3]=FIRST_GROUP+i;
            team=teams[i];
        }else{
            const Prelim* trainer=&prelims[n];
            r[0]=trainer->cls;r[1]=FIRST_PRELIM_NAME+n;r[2]=1;r[3]=FIRST_PRELIM_GROUP+n;
            team=trainer->team;
        }
        r[4]=6;
        for(int j=0;j<6;j++)FillMon(r+8+j*MON,&team[j],i,battle,boss);
    }
    return table;
}
int DiaulosDsOrangeTextCount(int file){
    return active&&((file>=76+FIRST_GROUP&&file<76+FIRST_GROUP+DS_ORANGE_STAGES)||
        (file>=76+FIRST_PRELIM_GROUP&&file<76+FIRST_PRELIM_GROUP+PRELIM_COUNT))?40:0;
}
void DiaulosDsOrangeMapTextId(int gym,int id){
    int i=gym-DS_ORANGE_FIRST_ROOM;
    if(active&&i>=0&&i<DS_ORANGE_STAGES)mapTextIds[i]=id;
}
static char lines[DS_ORANGE_STAGES+PRELIM_COUNT][40][120];
const char* DiaulosDsOrangeText(int file,int entry){
    if(!active)return NULL;
    if((file==41||file==72)&&entry==CLASS_LEADER-1)return "ORANGE LEADER";
    if((file==41||file==72)&&entry==CLASS_CHAMPION-1)return "ORANGE CHAMPION";
    if(file==42&&entry>=FIRST_NAME-1&&entry<FIRST_NAME-1+DS_ORANGE_STAGES)return names[entry-FIRST_NAME+1];
    if(file==42&&entry>=FIRST_PRELIM_NAME-1&&entry<FIRST_PRELIM_NAME-1+PRELIM_COUNT)
        return prelims[entry-FIRST_PRELIM_NAME+1].name;
    if(file==0x12&&entry>=57&&entry<57+DS_ORANGE_STAGES)return islands[entry-57];
    if(file==0x31){
        if(entry==0xD)return "ORANGE ISLANDS";
        for(int i=0;i<DS_ORANGE_STAGES;i++)if(entry>=0&&entry==mapTextIds[i])return islands[i];
    }
    int n=file-76-FIRST_PRELIM_GROUP;
    if(n>=0&&n<PRELIM_COUNT&&entry>=0&&entry<40){
        const Prelim* trainer=&prelims[n];
        char* line=lines[DS_ORANGE_STAGES+n][entry];
        if(entry>=33&&entry!=39)return "";
        const char* text=entry<=2?trainer->intro:entry>=28&&entry<=30?
            "Well fought! On to your next opponent.":entry>=25&&entry<=27?
            "Train hard and try this island again.":entry==39?"":"...";
        snprintf(line,120,"<FACE,%d,%d>%s",trainer->face,trainer->expression,text);
        return line;
    }
    int i=file-76-FIRST_GROUP;
    if(i<0||i>=DS_ORANGE_STAGES||entry<0||entry>=40)return NULL;
    if(entry>=33){
        static char face[DS_ORANGE_STAGES][20];
        snprintf(face[i],sizeof(face[i]),"<FACE,%d,0>",FIRST_PICTURE+i);
        return entry==39?face[i]:"";
    }
    const char* line=entry<=2?greeting[i]:entry>=28&&entry<=30?victory[i]:entry>=25&&entry<=27?defeat[i]:"...";
    snprintf(lines[i][entry],sizeof(lines[i][entry]),"<FACE,%d,0>%s",FIRST_PICTURE+i,line);
    return lines[i][entry];
}
// Actual small anime headshots, composited into the native trainer frame.
// No invented substitute face. Source attribution is in docs/ORANGE-ASSETS.md.
#include "ds/orange_portrait_art.inc"
static uint8_t picture[DS_ORANGE_STAGES][PICTURE_BYTES];
static int pictureReady[DS_ORANGE_STAGES];
uint32_t DiaulosDsOrangePortraitPixel(int i,int x,int y){
    if(i<0||i>=DS_ORANGE_STAGES||x<0||x>=N||y<0||y>=N)return 0;
    uint16_t v=kOrangePortraits[i][y*N+x];
    unsigned r=(v>>11)&31,g=(v>>6)&31,b=(v>>1)&31;
    return ((r*255/31)<<24)|((g*255/31)<<16)|((b*255/31)<<8)|255u;
}
static int BuildPortrait(int i){
    uint8_t* frame=ResourceManager_LoadTrainerImage(NULL,49,0);
    if(!frame)return 0;
    uint8_t* p=picture[i];memcpy(p,frame,PICTURE_BYTES);main_pool_try_free(frame);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int px=x+FRAME,py=y+FRAME;
        int off=8+2*(py*64+((py&1)?px^2:px));
        uint16_t v=kOrangePortraits[i][y*N+x];
        p[off]=(uint8_t)(v>>8);p[off+1]=(uint8_t)v;
    }
    return 1;
}
uint8_t* DiaulosDsOrangePicture(uint8_t* dest,int id,int expression,int* handled){
    (void)expression;int i=id-FIRST_PICTURE;
    *handled=active&&i>=0&&i<DS_ORANGE_STAGES;
    if(!*handled)return NULL;
    if(!pictureReady[i])pictureReady[i]=BuildPortrait(i);
    if(!pictureReady[i])return NULL;
    if(!dest)dest=main_pool_alloc(PICTURE_BYTES,0);
    if(dest)memcpy(dest,picture[i],PICTURE_BYTES);
    return dest;
}

// The four official badges and Winner's Trophy, cropped and resized for the native UI.
#include "ds/orange_badge_art.inc"
uint32_t DiaulosDsOrangeBadgePixel(int i,int x,int y) {
    if(i<0||i>=DS_ORANGE_STAGES||x<0||x>=DS_ORANGE_BADGE_SIZE||y<0||y>=DS_ORANGE_BADGE_SIZE)return 0;
    return kOrangeBadgePixels[i][y*DS_ORANGE_BADGE_SIZE+x];
}
uint32_t DiaulosDsOrangeTrophyPixel(int x,int y) {
    if(x<0||x>=DS_ORANGE_TROPHY_SIZE||y<0||y>=DS_ORANGE_TROPHY_SIZE)return 0;
    return kOrangeTrophyPixels[0][y*DS_ORANGE_TROPHY_SIZE+x];
}
