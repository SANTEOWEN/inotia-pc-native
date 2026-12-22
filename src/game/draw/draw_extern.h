/* draw_extern.h - foreign functions and globals src/game/draw uses whose
 * owners have no header yet. draw_fallback.c holds a stand-in for each one
 * that no other fallback file defines (see AGENTS.md, "Merging lanes"). */
#ifndef INOTIA_GAME_DRAW_EXTERN_H
#define INOTIA_GAME_DRAW_EXTERN_H

#include <stdint.h>

#include "game/char/charsystem.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- MATH ---------------------------------------------------------------- */
int MATH_Min(int a, int b);
int MATH_Max(int a, int b);
int MATH_GetRandom(int nMin, int nMax);
int MATH_Sin100(int nDegrees); /* times 100 */
int MATH_Cos100(int nDegrees);

/* ---- items on the map ------------------------------------------------------ */
extern int8_t MAPITEMSYSTEM_nCount;
void MAPITEMSYSTEM_Draw(void);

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
