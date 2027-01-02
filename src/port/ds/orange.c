// New Orange Crew campaign data, no game ROM or externally sourced portraits.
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
#define FIRST_PICTURE 68
#define PICTURE_BYTES 0x2008
#define FRAME 3
#define N 58
#define CLASS_LEADER 201
static int enabled,active,cleared;
static int mapTextIds[DS_ORANGE_STAGES];
static char sidecar[4096];
static const char* islands[]={"MIKAN ISLAND","NAVEL ISLAND","TROVITA ISLAND","KUMQUAT ISLAND","PUMMELO ISLAND"};
static const char* names[]={"CISSY","DANNY","RUDY","LUANA","DRAKE"};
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
void DiaulosDsOrangeRequest(int n){enabled=n!=0;active=0;}
int DiaulosDsOrangeRequested(void){return enabled;}
int DiaulosDsOrangeEnter(void){
    active=0;
    if(!enabled||!Path(sidecar,sizeof(sidecar),Port_FlashFilePath()))return 0;
    cleared=DiaulosDsOrangeLoad(Port_FlashFilePath());
    if(cleared<0)return 0;
    for(int i=0;i<DS_ORANGE_STAGES;i++)mapTextIds[i]=-1;
    active=1;return 1;
}
void DiaulosDsOrangeLeave(void){active=0;}
int DiaulosDsOrangeActive(void){return active;}
int DiaulosDsOrangeProgress(void){return active?cleared:0;}
int DiaulosDsOrangeVisible(int menu,int gym){
    int i=gym-DS_ORANGE_FIRST_ROOM;
    return active&&menu==1&&i>=0&&i<DS_ORANGE_STAGES&&i<=cleared;
}
int DiaulosDsOrangeWin(int gym){
    int i=gym-DS_ORANGE_FIRST_ROOM;
    if(!active||i<0||i>=DS_ORANGE_STAGES||i>cleared)return 0;
    if(i==cleared){
        if(!Save(cleared+1))return 0;
        cleared++;
    }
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
static void Put16(uint8_t* p,unsigned n){p[0]=n>>8;p[1]=n&255;}
extern int Port_MoveIsLegal(int species,int move,int level);
uint8_t* DiaulosDsOrangeTable(int file){
    int i=file-DS_ORANGE_FIRST_TABLE;
    if(!active||i<0||i>=DS_ORANGE_STAGES)return NULL;
    uint8_t* table=main_pool_alloc(4+ROW*2,0);
    if(!table)return NULL;
    memset(table,0,4+ROW);memset(table+4+ROW,255,ROW);
    table[0]=1;
    uint8_t* r=table+4;
    r[0]=CLASS_LEADER;r[1]=FIRST_NAME+i;r[2]=i==4?175:2;r[3]=FIRST_GROUP+i;r[4]=6;
    for(int j=0;j<6;j++){
        uint8_t* m=r+8+j*MON;
        m[0]=50;m[1]=teams[i][j].species;
        int count=0;
        for(int k=0;k<4;k++){
            int move=teams[i][j].moves[k];
            if(move&&Port_MoveIsLegal(m[1],move,50))m[4+count++]=move;
        }
        if(!count) {
            // The only intentionally single-move Pokémon in the campaign is Ditto.
            int fallback=m[1]==132?144:1;
            m[4]=fallback;
        }
        m[9]=128;
        for(int s=0;s<5;s++)Put16(m+10+s*2,8000+i*5500);
        Put16(m+20,0x5555+i*0x1111);
    }
    return table;
}
int DiaulosDsOrangeTextCount(int file){return active&&file>=76+FIRST_GROUP&&file<76+FIRST_GROUP+DS_ORANGE_STAGES?40:0;}
void DiaulosDsOrangeMapTextId(int gym,int id){
    int i=gym-DS_ORANGE_FIRST_ROOM;
    if(active&&i>=0&&i<DS_ORANGE_STAGES)mapTextIds[i]=id;
}
static char lines[DS_ORANGE_STAGES][33][120];
const char* DiaulosDsOrangeText(int file,int entry){
    if(!active)return NULL;
    if((file==41||file==72)&&entry==CLASS_LEADER-1)return "ORANGE LEADER";
    if(file==42&&entry>=FIRST_NAME-1&&entry<FIRST_NAME-1+DS_ORANGE_STAGES)return names[entry-FIRST_NAME+1];
    if(file==0x12&&entry>=57&&entry<57+DS_ORANGE_STAGES)return islands[entry-57];
    if(file==0x31){
        if(entry==0xD)return "ORANGE ISLANDS";
        for(int i=0;i<DS_ORANGE_STAGES;i++)if(entry>=0&&entry==mapTextIds[i])return islands[i];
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
// Original 58x58 pixel portraits, composited in the same frame used by other native trainers.
// Draw through geometric shapes, no borrowed artwork. Odd rows are word-swapped like ROM RGBA5551.
static uint8_t picture[DS_ORANGE_STAGES][PICTURE_BYTES];
static int pictureReady[DS_ORANGE_STAGES];
static uint8_t portraitArt[DS_ORANGE_STAGES][PICTURE_BYTES];
static int artReady[DS_ORANGE_STAGES];
static uint16_t OrangeArtColor(unsigned rgb){
    return (uint16_t)((((rgb>>19)&31)<<11)|(((rgb>>11)&31)<<6)|(((rgb>>3)&31)<<1)|1);
}
static void OrangeArtPixel(uint8_t* p,int x,int y,unsigned rgb){
    if(x<0||y<0||x>=N||y>=N)return;
    x+=FRAME;y+=FRAME;
    uint8_t* q=p+8+2*(y*64+((y&1)?x^2:x));
    uint16_t v=OrangeArtColor(rgb);q[0]=v>>8;q[1]=v&255;
}
static void OrangeArtRect(uint8_t*p,int x,int y,int w,int h,unsigned c){
    for(int a=y;a<y+h;a++)for(int b=x;b<x+w;b++)OrangeArtPixel(p,b,a,c);
}
static void OrangeArtEllipse(uint8_t*p,int cx,int cy,int rx,int ry,unsigned c){
    for(int y=cy-ry;y<=cy+ry;y++)for(int x=cx-rx;x<=cx+rx;x++){
        int dx=x-cx,dy=y-cy;
        if(dx*dx*ry*ry+dy*dy*rx*rx<=rx*rx*ry*ry)OrangeArtPixel(p,x,y,c);
    }
}
static void OrangeArtTri(uint8_t*p,int x,int y,int w,int h,unsigned c){
    for(int j=0;j<h;j++){int half=(j*w)/(2*h);OrangeArtRect(p,x-half,y+j,half*2+1,1,c);}
}
static void BuildArtwork(int i){
    uint8_t* p=portraitArt[i];
    static const unsigned bg[]={0x58b7d3,0x9ab5cd,0xa4b1e6,0x78c7a5,0xe49a59};
    static const unsigned hair[]={0x2b527b,0x684236,0x57413b,0xc05e36,0x31534a};
    static const unsigned skin[]={0xd99c69,0xdeac81,0xf1bd94,0xd99a6c,0xf2c49a};
    static const unsigned coat[]={0xf4ce50,0x357895,0xca5361,0xdb6940,0x324358};
    const unsigned outline=0x263141, sk=skin[i], hr=hair[i];
    OrangeArtRect(p,0,0,N,N,bg[i]);
    for(int y=4;y<N;y+=8)OrangeArtRect(p,0,y,N,1,0xffffff);
    OrangeArtEllipse(p,29,60,24,21,outline);OrangeArtEllipse(p,29,60,22,19,coat[i]);
    OrangeArtRect(p,24,38,10,10,outline);OrangeArtRect(p,26,38,6,9,sk);
    OrangeArtEllipse(p,29,23,18,20,outline);OrangeArtEllipse(p,29,23,16,18,hr);
    if(i==3){OrangeArtEllipse(p,12,24,8,16,hr);OrangeArtEllipse(p,46,24,8,16,hr);}
    OrangeArtEllipse(p,29,27,13,15,outline);OrangeArtEllipse(p,29,27,12,14,sk);
    OrangeArtEllipse(p,16,28,3,4,sk);OrangeArtEllipse(p,42,28,3,4,sk);
    if(i==0){OrangeArtTri(p,18,7,16,15,hr);OrangeArtTri(p,27,5,20,15,hr);OrangeArtRect(p,11,16,7,17,hr);OrangeArtRect(p,41,17,5,16,hr);}
    if(i==1){OrangeArtRect(p,13,12,32,5,0x5e9fe2);OrangeArtRect(p,14,16,30,2,outline);OrangeArtTri(p,17,5,12,8,hr);OrangeArtTri(p,27,2,14,11,hr);}
    if(i==2){OrangeArtTri(p,18,5,15,16,hr);OrangeArtTri(p,30,3,20,18,hr);OrangeArtTri(p,40,9,10,12,hr);}
    if(i==3){OrangeArtEllipse(p,20,12,9,8,hr);OrangeArtEllipse(p,35,11,11,9,hr);OrangeArtRect(p,13,27,4,15,hr);OrangeArtRect(p,42,26,4,16,hr);}
    if(i==4){OrangeArtTri(p,14,3,12,15,hr);OrangeArtTri(p,24,0,14,16,hr);OrangeArtTri(p,35,1,16,16,hr);OrangeArtTri(p,45,6,10,13,hr);}
    OrangeArtRect(p,20,24,6,2,outline);OrangeArtRect(p,32,24,6,2,outline);
    OrangeArtRect(p,21,27,5,4,0xf7f5ec);OrangeArtRect(p,32,27,5,4,0xf7f5ec);
    OrangeArtRect(p,23,27,2,4,outline);OrangeArtRect(p,33,27,2,4,outline);
    OrangeArtRect(p,28,31,2,3,0xad7154);OrangeArtRect(p,25,37,8,1,outline);
    if(i==0||i==3){OrangeArtPixel(p,15,32,0xffcf48);OrangeArtPixel(p,43,32,0xffcf48);}
    OrangeArtTri(p,29,45,18,8,0xf4eadb);
    if(i==4){OrangeArtRect(p,25,48,8,10,0x8c463c);}
    artReady[i]=1;
}
uint32_t DiaulosDsOrangePortraitPixel(int i,int x,int y){
    if(i<0||i>=DS_ORANGE_STAGES||x<0||x>=N||y<0||y>=N)return 0;
    if(!artReady[i])BuildArtwork(i);
    x+=FRAME;y+=FRAME;
    const uint8_t* p=portraitArt[i]+8+2*(y*64+((y&1)?x^2:x));
    uint16_t v=(uint16_t)(p[0]<<8|p[1]);
    unsigned r=(v>>11)&31,g=(v>>6)&31,b=(v>>1)&31;
    return ((r*255/31)<<24)|((g*255/31)<<16)|((b*255/31)<<8)|255u;
}
static int BuildPortrait(int i){
    uint8_t* frame=ResourceManager_LoadTrainerImage(NULL,49,0);
    if(!frame)return 0;
    uint8_t* p=picture[i];memcpy(p,frame,PICTURE_BYTES);main_pool_try_free(frame);
    if(!artReady[i])BuildArtwork(i);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int px=x+FRAME,py=y+FRAME;
        int off=8+2*(py*64+((py&1)?px^2:px));
        p[off]=portraitArt[i][off];p[off+1]=portraitArt[i][off+1];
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
