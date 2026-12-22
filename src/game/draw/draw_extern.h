/* draw_extern.h - foreign functions and globals src/game/draw uses whose
 * owners have no header yet. draw_fallback.c holds a stand-in for each one
 * that no other fallback file defines (see AGENTS.md, "Merging lanes"). */
#ifndef INOTIA_GAME_DRAW_EXTERN_H
#define INOTIA_GAME_DRAW_EXTERN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- MATH ---------------------------------------------------------------- */
int MATH_Min(int a, int b);
int MATH_Max(int a, int b);
int MATH_GetRandom(int nMin, int nMax);
int MATH_Sin100(int nDegrees); /* times 100 */
int MATH_Cos100(int nDegrees);

/* ---- game objects and characters ------------------------------------------
 * Only the fields MAP_DrawLayer reads; to be replaced by the structures of
 * their owners. */
typedef struct GOBJ_VIEW {
    int16_t           nX;    /* +0 pixels */
    int16_t           nY;    /* +2 */
    int8_t            unk_4; /* +4 not drawn unless 0 */
    struct GOBJ_VIEW *pNext; /* +8 */
} GOBJ_VIEW;

/* 0x430 bytes */
typedef struct CHAR_VIEW {
    uint8_t nState;      /* +0 0 free, 1 normal, 2 dying, 4 fades in, 5 and 7 fade out, 9 revives */
    uint8_t nStateFrame; /* +1 */
    int16_t nX;          /* +2 pixels */
    int16_t nY;          /* +4 */
    uint8_t unk_6[3];
    int8_t  nType;       /* +9 2 = NPC */
    int16_t nID;         /* +0xa */
    uint8_t unk_c[0x2e1 - 0xc];
    uint8_t unk_2e1;     /* +0x2e1 not 0: drawn 3 pixels lower, without a shadow */
    uint8_t unk_2e2[0x430 - 0x2e2];
} CHAR_VIEW;

#define CHARSYSTEM_POOL_SIZE 100

extern void  *GOBJPOOL_pListUsed;
extern void  *CHARSYSTEM_pPool;
extern int8_t MAPITEMSYSTEM_nCount;
void MAPITEMSYSTEM_Draw(void);
void GOBJ_Draw(void *pGObj, int x, int y, int bFront);
void CHAR_Draw(void *pChar, int x, int y);
void CHAR_DrawDying(void *pChar, int x, int y, int nFrame);
void CHAR_DrawRevive(void *pChar, int x, int y, int nFrame);
int  CHAR_IsDrawShadow(void *pChar);

/* ---- game state and tutorial --------------------------------------------- */
extern int     GAMESTATE_nState;
extern uint8_t t_dealersaveinfo;
extern uint8_t t_dealercheck;
extern uint8_t t_barricadesaveinfo;
extern uint8_t t_barricadecheck;
extern uint8_t tutorialdraw;
extern int64_t tutorialstate;
extern int64_t tutorial_tempX;
extern int64_t tutorial_tempY;
void TutorialDrawFocusing(int64_t nTarget);
void GAMEPLAY_DrawFocus(void);
void MAPSYSTEM_DrawQuestLink(void);

/* ---- system -------------------------------------------------------------- */
int         GetConfigLanguage(void);
const char *MEMORYTEXT_GetText(int nTextID);
void        GAMELOADER_FlushProgress(const char *szText, int nProgress, int nMax);

#ifdef __cplusplus
}
#endif
#endif
