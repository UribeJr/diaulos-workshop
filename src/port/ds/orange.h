// Optional Castle campaign. Native save and ordinary Castle progression stay separate.
#ifndef DIAULOS_ORANGE_H
#define DIAULOS_ORANGE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DS_ORANGE_FIRST_TABLE 100
#define DS_ORANGE_STAGES 5
#define DS_ORANGE_PORTRAIT_SIZE 58
#define DS_ORANGE_BADGE_SIZE 48
#define DS_ORANGE_TROPHY_SIZE 96
#define DS_ORANGE_FIRST_ROOM 5
#ifdef __ANDROID__
void DiaulosDsOrangeRequest(int enabled);
int DiaulosDsOrangeRequested(void);
int DiaulosDsOrangeEnter(void);
void DiaulosDsOrangeLeave(void);
int DiaulosDsOrangeActive(void);
int DiaulosDsOrangeLoad(const char* save);
int DiaulosDsOrangeProgress(void);
int DiaulosDsOrangeVisible(int menu, int gym);
int DiaulosDsOrangeBattleCount(int gym);
int DiaulosDsOrangeIsBoss(int gym,int battleIndex);
int DiaulosDsOrangeBeginIsland(int gym);
int DiaulosDsOrangeWin(int gym,int battleIndex);
int DiaulosDsOrangeTableId(int code, int gym);
uint8_t* DiaulosDsOrangeTable(int file);
int DiaulosDsOrangeTextCount(int file);
const char* DiaulosDsOrangeText(int file, int entry);
void DiaulosDsOrangeMapTextId(int gym,int id);
uint8_t* DiaulosDsOrangePicture(uint8_t* dest,int id,int expression,int* handled);
const char* DiaulosDsOrangeIsland(int index);
const char* DiaulosDsOrangeTrainer(int index);
// Actual anime headshot crops: 58x58 pixels, packed RRGGBBAA; no ROM required. 0 outside bounds.
uint32_t DiaulosDsOrangePortraitPixel(int index,int x,int y);
uint32_t DiaulosDsOrangeBadgePixel(int stage,int x,int y);
uint32_t DiaulosDsOrangeTrophyPixel(int x,int y);
int DiaulosDsOrangeTakeTrophyCelebration(void);
#else
static inline void DiaulosDsOrangeRequest(int n){(void)n;}
static inline int DiaulosDsOrangeTakeTrophyCelebration(void){return 0;}
static inline int DiaulosDsOrangeRequested(void){return 0;}
static inline int DiaulosDsOrangeEnter(void){return 0;}
static inline void DiaulosDsOrangeLeave(void){}
static inline int DiaulosDsOrangeActive(void){return 0;}
static inline int DiaulosDsOrangeProgress(void){return 0;}
static inline int DiaulosDsOrangeVisible(int menu,int gym){(void)menu;(void)gym;return 0;}
static inline int DiaulosDsOrangeBattleCount(int gym){(void)gym;return 0;}
static inline int DiaulosDsOrangeIsBoss(int gym,int battleIndex){(void)gym;(void)battleIndex;return 0;}
static inline int DiaulosDsOrangeBeginIsland(int gym){(void)gym;return 0;}
static inline int DiaulosDsOrangeWin(int gym,int battleIndex){(void)gym;(void)battleIndex;return 0;}
static inline int DiaulosDsOrangeTableId(int code,int gym){(void)code;(void)gym;return -1;}
static inline int DiaulosDsOrangeTextCount(int f){(void)f;return 0;}
static inline const char* DiaulosDsOrangeText(int f,int e){(void)f;(void)e;return 0;}
static inline void DiaulosDsOrangeMapTextId(int gym,int id){(void)gym;(void)id;}
static inline uint8_t* DiaulosDsOrangePicture(uint8_t* d,int i,int x,int* h){(void)d;(void)i;(void)x;*h=0;return 0;}
#endif
#ifdef __cplusplus
}
#endif
#endif
