"""Exercise the real White City / Stadium cup drivers with synthetic native scene calls.
No copyrighted ROM is required; this tests call ordering and argument handoff, not graphics.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
white = (root/"game/src/66990.c").read_text()
cup = (root/"game/src/674D0.c").read_text()
white = white[white.index("void Game_State03_StadiumSelect(void) {"):]
cup = cup[cup.index("s32 Stadium_RunCupSelect(s32 arg0"):cup.index("/* Game state 8:")]
rules = (root/"game/src/71E10.c").read_text()
rules = rules[rules.index("BattleRules *BattleRules_GetPreset(s32 arg0) {"):rules.index("/*\n * Returns ResourceManager_LoadImage",rules.index("BattleRules *BattleRules_GetPreset(s32 arg0) {"))]
mock = r'''
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#define UNUSED __attribute__((unused))
typedef int32_t s32; typedef uint32_t u32; typedef unsigned char u8;
typedef struct { int minLevel,maxLevel; unsigned unk_40; } BattleRules;
static BattleRules prime={100,100,~0u};
static BattleRules* D_8009F828[14];
static u8 D_81700000[1], D_81600000[1], D_81800000[1], D_82100000[1], D_82300000[1], D_81300000[1];
static u8 fragment11_ROM_START[1], fragment11_ROM_END[1], fragment12_ROM_START[1], fragment4_ROM_START[1], fragment5_ROM_START[1],
    fragment25_ROM_START[1], fragment26_ROM_START[1], fragment18_ROM_START[1], fragment18_ROM_END[1],
    fragment19_ROM_START[1], fragment20_ROM_START[1], fragment14_ROM_START[1], fragment15_ROM_START[1];
static int D_8009DEC0, state, pool, pending, active, cupResult, whiteResult, teamResult, teamArgs, failBegin;
static int whiteSeen, cupSeen, teamSeen, custom, mode, room, indexValue, tableMode, tableRoom, audioReady;
void GbPak_DisablePullShutdown(int i){(void)i;}
void Game_SetState(int i){state=i;}
void main_pool_push_state(int i){(void)i;pool++;}
void main_pool_pop_state(int i){(void)i;assert(pool>0);pool--;}
void Fragment_Load(u32 a, void*b, void*c){(void)a;(void)b;(void)c;}
void Gfx_InitDisplayListBuffers(int a,int b){(void)a;(void)b;}
int StageContext_Allocate(int a,int b,int c,int d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 1;}
void StageContext_Activate(int a){assert(a);}
void StageContext_Deactivate(void){}
void Gfx_FreeDisplayListBuffers(void){}
void func_8006A328(int n){(void)n;}
void BattleSetup_ResetTeamEntry(void){}
void Audio_SetModeBlocking(int a,int b,int c){(void)a;(void)b;(void)c;}
void Audio_RequestIfChanged(int a){if(a==0x33)audioReady=1;}
void* BattleSetup_CreateCupSelectArgs(int a){(void)a;return &prime;}
void func_8006CAC0(void*p){assert(p==&prime);}
int DiaulosDsTowerPending(void){return pending;}
int DiaulosDsTowerBegin(void){assert(whiteSeen&&cupSeen&&audioReady);active=failBegin?0:pending;return active;}
int DiaulosDsTowerActive(void){return active!=0;}
int DiaulosDsOrangeActive(void){return 0;}
int DiaulosDsTowerLevel(void){return active;}
int DiaulosDsTowerIndex(void){return 4;}
void DiaulosDsTowerEnd(void){active=0;}
BattleRules* BattleRules_GetPreset(int i);
int func_800668D0(int i){return i==3?3:i==2?1:i==1?0:2;}
int func_80066924(int i){return i;}
void BattleSetup_SetModeCode(int i){mode=i;}
void BattleSetup_SetRoom(int i){room=i;}
int BattleSetup_GetModeCode(void){return mode;}
int BattleSetup_GetRoom(void){return room;}
int BattleSetup_IsRound2(void){return 0;}
int BattleSetup_GetRulesForRoom(int a,int b,int c){(void)a;(void)b;(void)c;return 12;}
void BattleSetup_SetRules(int i){assert(i==12);custom=0;}
void BattleSetup_SetCustomRules(BattleRules*r){(void)r;custom=1;}
void BattleSetup_SetTrainerSet(int m,int r,int round){(void)round;tableMode=m;tableRoom=r;}
void BattleSetup_SetBattleIndex(int i){indexValue=i;}
void func_8006B7D8(int i){(void)i;}
void* BattleSetup_BuildTeamEntryArgs(void){return teamArgs?BattleRules_GetPreset(12):NULL;}
intptr_t Fragment_LoadAndCall(u32 a,void*b,void*c,uintptr_t d,void*e){
    (void)a;(void)c;(void)d;(void)e;
    if(b==fragment25_ROM_START){whiteSeen++;return whiteResult;}
    if(b==fragment19_ROM_START){assert(whiteSeen&&audioReady&&!active);cupSeen++;return teamSeen && teamResult==0 ? 0 : cupResult;}
    assert(b==fragment14_ROM_START&&cupSeen&&audioReady);teamSeen++;return teamResult;
}
static void reset(void){state=pool=active=whiteSeen=cupSeen=teamSeen=custom=mode=room=indexValue=tableMode=tableRoom=audioReady=failBegin=0;whiteResult=1;cupResult=(2<<16)|3;teamResult=teamArgs=1;pending=50;}
'''
test = r'''
int main(void){
    u32 last; D_8009F828[12]=D_8009F828[13]=&prime;
    reset();last=2;
    Game_State03_StadiumSelect();assert(whiteSeen==1&&state==8&&pending==50&&pool==0);
    assert(Stadium_RunCupSelect(1,&last)==4);
    assert(cupSeen==1&&teamSeen==1&&active==50&&pending==50&&!custom&&mode==3&&room==2&&tableMode==3&&tableRoom==2&&indexValue==0&&pool==0);
    BattleRules *applied=BattleRules_GetPreset(12);
    assert(applied!=&prime&&applied->minLevel==1&&applied->maxLevel==50&&!(applied->unk_40&((1u<<30)|(1u<<29)))&&prime.maxLevel==100);
    DiaulosDsTowerEnd(); assert(BattleRules_GetPreset(12)==&prime);
    reset();pending=0;last=2;Game_State03_StadiumSelect();assert(Stadium_RunCupSelect(1,&last)==4);
    assert(!active&&!custom&&mode==3&&room==2&&indexValue==0&&pool==0);
    reset();cupResult=0;last=2;Game_State03_StadiumSelect();assert(Stadium_RunCupSelect(1,&last)==0&&!teamSeen&&!active&&pool==0);
    reset();failBegin=1;last=2;Game_State03_StadiumSelect();assert(Stadium_RunCupSelect(1,&last)==0&&!teamSeen&&!active&&pool==0);
    reset();teamArgs=0;last=2;Game_State03_StadiumSelect();assert(Stadium_RunCupSelect(1,&last)==0&&pool==0);
    reset();teamResult=0;last=2;Game_State03_StadiumSelect();assert(Stadium_RunCupSelect(1,&last)==0&&teamSeen==1&&pool==0);
    reset();cupResult=(1<<16)|2;last=2;Game_State03_StadiumSelect();assert(Stadium_RunCupSelect(1,&last)==4&&mode==1&&room==1&&!active&&pending==50&&pool==0);
    puts("Native White City and Cup Select order, Tower handoff, normal mode, cancellation and missing args passed");
}
'''
with tempfile.TemporaryDirectory(prefix="tower-entry-") as d:
    file=Path(d)/"entry.c"
    file.write_text(mock+white+cup+rules+test)
    subprocess.run(["cc","-std=c99","-Wno-pointer-to-int-cast",str(file),"-o",str(Path(d)/"entry")],check=True)
    subprocess.run([str(Path(d)/"entry")],check=True)
