/* draw_fallback.c - stand-ins for the foreign symbols of draw_extern.h until
 * their owners land. NOT decompiled code. Each one sits inside
 * "#ifndef INOTIA_HAVE_<name>", which cmake/inotia_core.cmake defines as soon
 * as another source file under src/ defines <name>. */
#include "game/draw/draw_extern.h"

#include <stddef.h>

#ifndef INOTIA_HAVE_MATH_Sin100
int MATH_Sin100(int nDegrees)
{
    /* MATH_nSin100, 0x2d70ac */
    static const int8_t aSin[91] = {
        0, 2, 3, 5, 7, 9, 10, 12, 14, 16, 17, 19, 21, 22, 24, 26,
        28, 29, 31, 33, 34, 36, 37, 39, 41, 42, 44, 45, 47, 48, 50, 52,
        53, 54, 56, 57, 59, 60, 62, 63, 64, 66, 67, 68, 69, 71, 72, 73,
        74, 75, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 87, 88, 89,
        90, 91, 91, 92, 93, 93, 94, 95, 95, 96, 96, 97, 97, 97, 98, 98,
        98, 99, 99, 99, 99, 100, 100, 100, 100, 100, 100
    };

    nDegrees = (nDegrees % 360 + 360) % 360;
    if (nDegrees <= 90)
        return aSin[nDegrees];
    if (nDegrees < 180)
        return aSin[180 - nDegrees];
    return -MATH_Sin100(nDegrees - 180);
}
#endif

#ifndef INOTIA_HAVE_MATH_Cos100
int MATH_Cos100(int nDegrees) { return MATH_Sin100(nDegrees + 90); }
#endif

#ifndef INOTIA_HAVE_GetConfigLanguage
int GetConfigLanguage(void) { return 0; } /* English */
#endif

#ifndef INOTIA_HAVE_MEMORYTEXT_GetText
const char *MEMORYTEXT_GetText(int nTextID)
{
    (void)nTextID;
    return "";
}
#endif

#ifndef INOTIA_HAVE_GAMELOADER_FlushProgress
void GAMELOADER_FlushProgress(const char *szText, int nProgress, int nMax)
{
    (void)szText;
    (void)nProgress;
    (void)nMax;
}
#endif

/* ---- what stands on the map ---------------------------------------------- */
#ifndef INOTIA_HAVE_GOBJPOOL_pListUsed
void *GOBJPOOL_pListUsed;
#endif
#ifndef INOTIA_HAVE_CHARSYSTEM_pPool
void *CHARSYSTEM_pPool;
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_nCount
int8_t MAPITEMSYSTEM_nCount;
#endif
#ifndef INOTIA_HAVE_MAPITEMSYSTEM_Draw
void MAPITEMSYSTEM_Draw(void) {}
#endif
#ifndef INOTIA_HAVE_GOBJ_Draw
void GOBJ_Draw(void *pGObj, int x, int y, int bFront) { (void)pGObj; (void)x; (void)y; (void)bFront; }
#endif
#ifndef INOTIA_HAVE_CHAR_Draw
void CHAR_Draw(void *pChar, int x, int y) { (void)pChar; (void)x; (void)y; }
#endif
#ifndef INOTIA_HAVE_CHAR_DrawDying
void CHAR_DrawDying(void *pChar, int x, int y, int nFrame) { (void)pChar; (void)x; (void)y; (void)nFrame; }
#endif
#ifndef INOTIA_HAVE_CHAR_DrawRevive
void CHAR_DrawRevive(void *pChar, int x, int y, int nFrame) { (void)pChar; (void)x; (void)y; (void)nFrame; }
#endif
#ifndef INOTIA_HAVE_CHAR_IsDrawShadow
int CHAR_IsDrawShadow(void *pChar) { (void)pChar; return 1; }
#endif

/* ---- game state and tutorial --------------------------------------------- */
#ifndef INOTIA_HAVE_GAMESTATE_nState
int GAMESTATE_nState;
#endif
#ifndef INOTIA_HAVE_t_dealersaveinfo
uint8_t t_dealersaveinfo;
#endif
#ifndef INOTIA_HAVE_t_dealercheck
uint8_t t_dealercheck;
#endif
#ifndef INOTIA_HAVE_t_barricadesaveinfo
uint8_t t_barricadesaveinfo;
#endif
#ifndef INOTIA_HAVE_t_barricadecheck
uint8_t t_barricadecheck;
#endif
#ifndef INOTIA_HAVE_tutorialdraw
uint8_t tutorialdraw;
#endif
#ifndef INOTIA_HAVE_tutorialstate
int64_t tutorialstate;
#endif
#ifndef INOTIA_HAVE_tutorial_tempX
int64_t tutorial_tempX;
#endif
#ifndef INOTIA_HAVE_tutorial_tempY
int64_t tutorial_tempY;
#endif
#ifndef INOTIA_HAVE_TutorialDrawFocusing
void TutorialDrawFocusing(int64_t nTarget) { (void)nTarget; }
#endif
#ifndef INOTIA_HAVE_GAMEPLAY_DrawFocus
void GAMEPLAY_DrawFocus(void) {}
#endif
#ifndef INOTIA_HAVE_MAPSYSTEM_DrawQuestLink
void MAPSYSTEM_DrawQuestLink(void) {}
#endif
