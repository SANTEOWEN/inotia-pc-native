/* util.h - UTIL_* helpers: rectangles, directions, dice, number/text
 * helpers, stopwatch. Source: /tmp/work/decomp_raw/src/UTIL.c. */
#ifndef INOTIA_GAME_CORE_UTIL_H
#define INOTIA_GAME_CORE_UTIL_H

#include <stdint.h>

#include "game/core/spr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Directions used everywhere in the game (UTIL_GetCoordFromDirection). */
enum {
    DIR_DOWN  = 0, /* +y */
    DIR_LEFT  = 1, /* -x */
    DIR_UP    = 2, /* -y */
    DIR_RIGHT = 3  /* +x */
};

/* x, y, width, height (UTIL_SetRect, UTIL_AddRect). */
typedef struct UTILRECT {
    int nX;
    int nY;
    int nW;
    int nH;
} UTILRECT;

/* left, top, right, bottom as shorts (UTIL_IsOverlappedRectangle & co). */
typedef struct UTILBOX {
    int16_t nX1;
    int16_t nY1;
    int16_t nX2;
    int16_t nY2;
} UTILBOX;

typedef struct UTILSTOPWATCH {
    int64_t nStart;   /* CS_knlCurrentTime at Start (and at the last Stop) */
    int64_t nElapsed; /* ms of the last Start..Stop */
    int     nCount;   /* Starts since Reset */
} UTILSTOPWATCH;

/* UTIL_CopyText / UTIL_ReleaseText flags */
#define UTIL_TEXT_COPY  1 /* duplicate the text into MEM */
#define UTIL_TEXT_FREE  2 /* the text was made with MEM_Malloc and is handed over */
#define UTIL_TEXT_OWNED 3 /* ReleaseText: free when any of these bits is set */

extern uint8_t UTIL_bLoadeadUDID;
extern char    UTIL_pUDID[64];
extern char    UTIL_pPhoneNumber[16];

void  UTIL_SetRect(UTILRECT *pRect, int nX, int nY, int nW, int nH);
void  UTIL_AddRect(UTILRECT *pRect, const UTILRECT *pAdd);
int   UTIL_GetTargetScore(int nX, int nY, int nTX, int nTY, int nDirection, int nRange);
int   UTIL_Calculate(int nOp, int nValue, int nOperand);
int   UTIL_GetDirection(int nX, int nY, int nTX, int nTY);
void  UTIL_GetCoordFromDirection(int nX, int nY, int nDirection, int nDistance, int *pnX, int *pnY);
int   UTIL_GetDirectionFrame(unsigned nDirection);
int   UTIL_GetDirectionType(int nID);
int   UTIL_GetDirectionEx(int nX, int nY, int nTX, int nTY, int *pnDirection8);
int   UTIL_GetDirectionFrameEx(int nType, unsigned nDirection, unsigned nDirection3, uint8_t *pbFlip);
int   UTIL_AddUniqueToArray(int16_t *pArray, int *pnCount, int nMax, int16_t nValue);
int   UTIL_ReadFile(const char *szName, uint8_t **ppData, int *pnSize);
int   UTIL_IsBlockedAsBlock(int nX1, int nY1, int nX2, int nY2, int nBX, int nBY, int nRadius);
void  UTIL_Itoa(int nValue, char *szOut);
void  UTIL_ItoaAsCurrency(int nValue, char *szOut);
int   UTIL_PlayDiceEx(int nMin, int nMax, int nCount);
int   UTIL_PlayDice(int nMin, int nMax, int nCount);
int   UTIL_GetBitValue(int nValue, int nHighBit, int nLowBit);
int   UTIL_SetBitValue(int nValue, int nHighBit, int nLowBit, int nField);
int   UTIL_GetNextNumber(int n, int nModulo);
int   UTIL_GetPreviousNumber(int n, int nModulo);
int   UTIL_IsOverlappedRectangle(const UTILBOX *a, const UTILBOX *b);
int   UTIL_GetIntersectionArea(const UTILBOX *a, const UTILBOX *b);
int   UTIL_GetRectDirection(const UTILBOX *a, const UTILBOX *b);
char *UTIL_GetUDID(void);
int   UTIL_LoadPhoneNumber(char *szOut);
char *UTIL_GetPhoneNumber(void);
int   UTIL_GetRectDistance(const UTILBOX *a, const UTILBOX *b);
int   UTIL_GetNextTextIndex(const char *szText, int nIndex);
void  UTIL_GetDisplayText(const char *szText, char *szOut, int nMaxWidth);
int   UTIL_CopyText(char **pszOut, char *szText, unsigned nFlags);
void  UTIL_ReleaseText(char **pszText, unsigned nFlags);
int   UTIL_IsSpaceText(const char *szText);
int   UTIL_LoadSpriteListFromResource(const char *szName, SPR **ppList, int nFirst, int nCount);
int   UTIL_CheckDSLock(void);
int   UTIL_CheckRoamig(void);
int   UTIL_CheckAirplane(void);
int   UTIL_CheckNetworkDisable(void);
void  UTIL_StopWatch_Reset(UTILSTOPWATCH *pWatch);
void  UTIL_StopWatch_Start(UTILSTOPWATCH *pWatch);
void  UTIL_StopWatch_Stop(UTILSTOPWATCH *pWatch);
void  UTIL_StopWatch_Draw(UTILSTOPWATCH *pWatch, int bOnScreen, int nX, int nY);
void  UTIL_Sleep(void);

#ifdef __cplusplus
}
#endif
#endif
