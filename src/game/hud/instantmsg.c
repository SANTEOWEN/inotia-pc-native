/* instantmsg.c - INSTANTMSGSYSTEM_*: a pool of eight messages without gaps. */
#include "game/hud/instantmsg.h"

#include <stddef.h>
#include <string.h>

#include "game/char/char.h"
#include "game/core/core_extern.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/ui/container.h"
#include "game/ui/textctrl.h"
#include "game/ui/uiporting.h"

#define FADE_FRAMES 4 /* 25% each (name invented) */

INSTANTMSG *INSTANTMSGSYSTEM_pPool;     /* 0x302e80 */
uint8_t     INSTANTMSGSYSTEM_nCount;    /* 0x302e88 */
int8_t      INSTANTMSGSYSTEM_nTipCount; /* 0x302e89 */

/* The name of a map opens in a strip, stays, and fades away to both sides:
 * height of the strip, its alpha, spread, alpha of the text (0xb3f40; 0xb3df0 has
 * the same with the heights of the software renderer) */
typedef struct MAPNAMEFRAME { /* name invented */
    uint8_t nHeight, nHeightGRP, nBackAlpha, nSpread, nTextAlpha;
} MAPNAMEFRAME;
static const MAPNAMEFRAME s_aMapNameFrame[INSTANTMSG_MAPNAME_FRAMES] = {
    { 15, 5, 50, 0, 0 },    { 21, 7, 50, 0, 0 },    { 54, 18, 50, 0, 0 },  { 60, 20, 50, 0, 0 },
    { 60, 20, 50, 0, 25 },  { 60, 20, 50, 0, 50 },  { 60, 20, 50, 0, 75 }, { 60, 20, 50, 0, 100 },
    { 60, 20, 37, 0, 100 }, { 60, 20, 25, 0, 100 }, { 60, 20, 12, 0, 100 }, { 60, 20, 6, 0, 100 },
    { 60, 20, 0, 0, 100 },  { 60, 20, 0, 0, 100 },  { 60, 20, 0, 0, 100 }, { 60, 20, 0, 1, 75 },
    { 60, 20, 0, 2, 62 },   { 60, 20, 0, 3, 50 },   { 60, 20, 0, 4, 37 },  { 60, 20, 0, 5, 25 },
    { 60, 20, 0, 6, 12 }
};

/* ---- one message ----------------------------------------------------------------- */

/* 0x1f1054 size 52 */
void INSTANTMSG_Destroy(INSTANTMSG *pMsg)
{
    UTIL_ReleaseText(&pMsg->szText, pMsg->nTextFlags);
    INSTANTMSG_Initialize(pMsg);
}

/* 0x1f1088 size 20 */
void INSTANTMSG_Initialize(INSTANTMSG *pMsg)
{
    pMsg->szText = NULL;
    pMsg->nTextFlags = 0;
    pMsg->pChar = NULL;
    pMsg->nFrame = 0;
}

/* 0x1f109c size 52 */
void INSTANTMSG_Copy(const INSTANTMSG *pSrc, INSTANTMSG *pDst)
{
    if (pSrc != NULL && pDst != NULL)
        *pDst = *pSrc;
}

/* White text with a black shadow one pixel off (part of INSTANTMSG_Draw, name
 * invented) */
static void INSTANTMSG_DrawShadowText(const char *szText, int x, int y)
{
    GRPX_SetFontColor(GRPX_GetColorFromGRP((unsigned)COLOR_nValue[1]));
    GRPX_DrawStringWithFont(szText, x + 1, y + 1, GRPX_ALIGN_CENTER, 1);
    GRPX_SetFontColor(GRPX_GetColorFromGRP((unsigned)COLOR_nValue[0]));
    GRPX_DrawStringWithFont(szText, x, y, GRPX_ALIGN_CENTER, 1);
}

/* INSTANTMSG_TIP (part of INSTANTMSG_Draw, name invented) */
static void INSTANTMSG_DrawTip(const INSTANTMSG *pMsg)
{
    X_TEXTCTRL ctrl;

    X_TEXTCTRL_InitTextControl(&ctrl);
    X_TEXTCTRL_SetTextControl(&ctrl, pMsg->szText, SGL_GetScreenWidth() - pMsg->nX - 100, 0, 1, 0xffffffff);
    GRPX_FillRectRGBAlpha(0, 0x98, SGL_GetScreenWidth(), ctrl.nHeight + 20, 0, 0, 0, 60);
    X_TEXTCTRL_DrawTextControl(&ctrl, pMsg->nX, 0xa2);
    X_TEXTCTRL_DestroyTextControl(&ctrl);
}

/* INSTANTMSG_BALLOON (part of INSTANTMSG_Draw, name invented) */
static void INSTANTMSG_DrawBalloon(const INSTANTMSG *pMsg)
{
    X_TEXTCTRL ctrl;
    int x = pMsg->nX, y = pMsg->nY, nWidth, nHeight;

    if (pMsg->pChar != NULL) {
        int nFaceX = 0, nFaceY = 0;

        CHAR_GetFaceOffset(pMsg->pChar, &nFaceX, &nFaceY);
        x = pMsg->pChar->nX - nFaceX - 10;
        y = pMsg->pChar->nY - nFaceY - 22;
    }
    nWidth = GRPX_GetTextWidthWithFont(pMsg->szText, (int)strlen(pMsg->szText), 0);
    nWidth = nWidth > 220 ? 220 : nWidth < 35 ? 35 : nWidth;
    X_TEXTCTRL_InitTextControl(&ctrl);
    X_TEXTCTRL_SetTextControl(&ctrl, pMsg->szText, nWidth, 0, 0, 0xff000000);
    nHeight = ctrl.nHeight + 10;

    y -= nHeight / 2; /* stays on the map */
    if (x > MAP_nW * 16 + 70 - nWidth)
        x = MAP_nW * 16 + 70 - nWidth;
    x = x < 0 ? 0 : x;
    if (y > MAP_nH * 16 - nHeight)
        y = MAP_nH * 16 - nHeight;
    y = y < 0 ? 0 : y;
    x += MAP_nDisplayBX - MAP_nDisplayBTX * 16;
    y += MAP_nDisplayBY - MAP_nDisplayBTY * 16;
    Point_ChangeGameBufferPosToUIBufferPos(&x, &y);
    UIPorting_DrawBalloonRect(x, y, nWidth, nHeight);
    X_TEXTCTRL_DrawTextControl(&ctrl, x, y + 5);
    X_TEXTCTRL_DestroyTextControl(&ctrl);
}

/* 0x1f10d0 size 1428 */
void INSTANTMSG_Draw(const INSTANTMSG *pMsg)
{
    const int nLeft = pMsg->nFrames - pMsg->nFrame;
    int nAlpha = nLeft < FADE_FRAMES ? nLeft * 25 : 100;

    nAlpha = nAlpha < 0 ? 0 : nAlpha;
    switch (pMsg->nType) {
    case INSTANTMSG_NOTICE:
        if (nAlpha != 100)
            GRPX_SetFontAlpha(nAlpha);
        INSTANTMSG_DrawShadowText(pMsg->szText, SGL_GetScreenWidth() / 2, SGL_GetScreenHeight() * 3 / 10);
        if (nAlpha != 100)
            GRPX_SetFontAlpha(100);
        break;
    case INSTANTMSG_TIP:
        INSTANTMSG_DrawTip(pMsg);
        break;
    case INSTANTMSG_BALLOON:
        INSTANTMSG_DrawBalloon(pMsg);
        break;
    case INSTANTMSG_MAPNAME:
        INSTANTMSGPorting_DrawMapName(pMsg->szText, pMsg->nFrame);
        break;
    case INSTANTMSG_NPCNAME:
        INSTANTMSGPorting_DrawNPCName(pMsg->szText, pMsg->nFrame, pMsg->nFrames);
        break;
    case INSTANTMSG_STRIP:
        GRPX_FillRectRGBAlpha(0, 0x31, SGL_GetScreenWidth(), (int)GRPX_GetFontHeight(1) + 8, 0, 0, 0,
                              (unsigned)nAlpha * 7 / 10);
        if (nAlpha != 100)
            GRPX_SetFontAlpha(nAlpha);
        INSTANTMSG_DrawShadowText(pMsg->szText, SGL_GetScreenWidth() / 2, 0x35);
        if (nAlpha != 100)
            GRPX_SetFontAlpha(100);
        break;
    default:
        break;
    }
}

/* 0x1f1664 size 100 */
void INSTANTMSGPorting_DrawMapName(const char *szText, unsigned nFrame)
{
    const MAPNAMEFRAME *pFrame;

    if (nFrame >= INSTANTMSG_MAPNAME_FRAMES)
        return;
    pFrame = &s_aMapNameFrame[nFrame];
    INSTANTMSGPorting_DrawNameFrame(szText, (SGL_GetScreenHeight() - (int)GRPX_GetFontHeight(1)) >> 1,
                                    pFrame->nHeight, pFrame->nBackAlpha, pFrame->nSpread, pFrame->nTextAlpha);
}

/* The alpha of strip and text of an NPC's name (inlined, name invented) */
static int INSTANTMSG_GetNPCNameAlpha(int nFrame, int nFrames, int *pnTextAlpha)
{
    const int nStep = nFrame < FADE_FRAMES ? nFrame : nFrames - nFrame;

    *pnTextAlpha = nStep < FADE_FRAMES ? nStep * 25 : 100;
    return nStep < FADE_FRAMES ? nStep * 25 : 75;
}

/* 0x1f16c8 size 64 */
void INSTANTMSGPorting_DrawNPCName(const char *szText, int nFrame, int nFrames)
{
    int nTextAlpha;
    const int nBackAlpha = INSTANTMSG_GetNPCNameAlpha(nFrame, nFrames, &nTextAlpha);

    INSTANTMSGPorting_DrawNameFrame(szText, 0x38, 0x2d, nBackAlpha, 0, nTextAlpha);
}

/* 0x1f1708 size 268 */
void INSTANTMSG_DrawNameFrame(const char *szText, int y, int nHeight, int nBackAlpha, int nSpread,
                              int nTextAlpha)
{
    int x = GRP_nDisplayW >> 1;

    if (nBackAlpha > 0) {
        GRP_nColor = (uint64_t)COLOR_nValue[1];
        GRP_AddAlpha(nBackAlpha);
        GRP_FillRect(0, y - (nHeight >> 1), GRP_nDisplayW, nHeight);
        GRP_RemoveFilter();
    }
    if (nTextAlpha <= 0)
        return;
    GRP_nColor = (uint64_t)COLOR_nValue[0];
    if (nTextAlpha != 100)
        GRP_AddAlpha(nTextAlpha);
    if (nSpread > 0) {
        GRP_DrawString(szText, x - nSpread, y - 6, 2);
        x += nSpread;
    }
    GRP_DrawString(szText, x, y - 6, 2);
    if (nTextAlpha != 100)
        GRP_RemoveFilter();
}

/* 0x1f1814 size 288 */
void INSTANTMSGPorting_DrawNameFrame(const char *szText, int y, int nHeight, int nBackAlpha, int nSpread,
                                     int nTextAlpha)
{
    int x = SGL_GetScreenWidth() >> 1;

    if (nBackAlpha > 0)
        GRPX_FillRectRGBAlpha(0, y - (nHeight >> 1), SGL_GetScreenWidth(), nHeight, 0, 0, 0,
                              (unsigned)nBackAlpha);
    if (nTextAlpha <= 0)
        return;
    y -= (int)GRPX_GetFontHeight(1) >> 1;
    GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
    if (nTextAlpha != 100)
        GRPX_SetFontAlpha(nTextAlpha);
    if (nSpread > 0) {
        GRPX_DrawStringWithFont(szText, x - nSpread, y, GRPX_ALIGN_CENTER, 1);
        x += nSpread;
    }
    GRPX_DrawStringWithFont(szText, x, y, GRPX_ALIGN_CENTER, 1);
    if (nTextAlpha != 100)
        GRPX_SetFontAlpha(100);
}

/* 0x1f1934 size 276: INSTANTMSG_DrawNameFrame with y 38 and height 20, inlined */
void INSTANTMSG_DrawNPCName(const char *szText, int nFrame, int nFrames)
{
    int nTextAlpha;
    const int nBackAlpha = INSTANTMSG_GetNPCNameAlpha(nFrame, nFrames, &nTextAlpha);

    INSTANTMSG_DrawNameFrame(szText, 0x26, 20, nBackAlpha, 0, nTextAlpha);
}

/* 0x1f1a48 size 56 */
void INSTANTMSG_DrawMapName(const char *szText, unsigned nFrame)
{
    const MAPNAMEFRAME *pFrame;

    if (nFrame >= INSTANTMSG_MAPNAME_FRAMES)
        return;
    pFrame = &s_aMapNameFrame[nFrame];
    INSTANTMSG_DrawNameFrame(szText, (GRP_nDisplayH - 12) >> 1, pFrame->nHeightGRP, pFrame->nBackAlpha,
                             pFrame->nSpread, pFrame->nTextAlpha);
}

/* ---- the pool ------------------------------------------------------------------------ */

/* 0x1f1a80 size 148 */
void INSTANTMSGSYSTEM_Initialize(void)
{
    int i;

    INSTANTMSGSYSTEM_nCount = 0;
    INSTANTMSGSYSTEM_nTipCount = 0;
    for (i = 0; i < INSTANTMSGSYSTEM_POOL_SIZE; i++)
        INSTANTMSG_Initialize(&INSTANTMSGSYSTEM_pPool[i]);
}

/* 0x1f1b14 size 192 */
void INSTANTMSGSYSTEM_Create(void)
{
    INSTANTMSGSYSTEM_nCount = 0;
    INSTANTMSGSYSTEM_nTipCount = 0;
    INSTANTMSGSYSTEM_pPool = MEM_Malloc(INSTANTMSGSYSTEM_POOL_SIZE * sizeof(INSTANTMSG));
    if (INSTANTMSGSYSTEM_pPool != NULL)
        INSTANTMSGSYSTEM_Initialize();
}

/* 0x1f1bd4 size 80 */
void INSTANTMSGSYSTEM_Destroy(void)
{
    if (INSTANTMSGSYSTEM_pPool != NULL) {
        INSTANTMSGSYSTEM_Unload();
        MEM_Free(INSTANTMSGSYSTEM_pPool);
        INSTANTMSGSYSTEM_pPool = NULL;
    }
    INSTANTMSGSYSTEM_nCount = 0;
    INSTANTMSGSYSTEM_nTipCount = 0;
}

/* 0x1f1c24 size 320 */
void INSTANTMSGSYSTEM_Unload(void)
{
    int i;

    if (INSTANTMSGSYSTEM_pPool == NULL) /* PORT: not checked in the original */
        return;
    for (i = 0; i < INSTANTMSGSYSTEM_POOL_SIZE; i++)
        INSTANTMSG_Destroy(&INSTANTMSGSYSTEM_pPool[i]);
    INSTANTMSGSYSTEM_nCount = 0;
    INSTANTMSGSYSTEM_nTipCount = 0;
}

/* 0x1f1d64 size 80: the smallest nFrame, so really the newest (sic) */
int INSTANTMSGSYSTEM_GetOldestSlot(void)
{
    int i, nFound = 0;

    if (INSTANTMSGSYSTEM_nCount == 0)
        return -1;
    for (i = 1; i < INSTANTMSGSYSTEM_nCount; i++)
        if (INSTANTMSGSYSTEM_pPool[i].nFrame < INSTANTMSGSYSTEM_pPool[nFound].nFrame)
            nFound = i;
    return nFound;
}

/* 0x1f1db4 size 224: a full pool gives up one; its text is not freed (sic) */
int INSTANTMSGSYSTEM_AllocateSlot(void)
{
    if (INSTANTMSGSYSTEM_nCount >= INSTANTMSGSYSTEM_POOL_SIZE)
        INSTANTMSGSYSTEM_RemoveSlot((unsigned)INSTANTMSGSYSTEM_GetOldestSlot());
    return INSTANTMSGSYSTEM_nCount;
}

/* 0x1f1e94 size 192: the last one takes its place */
int INSTANTMSGSYSTEM_RemoveSlot(unsigned nSlot)
{
    if (nSlot >= INSTANTMSGSYSTEM_nCount)
        return 0;
    if (INSTANTMSGSYSTEM_pPool[nSlot].nType == INSTANTMSG_TIP && --INSTANTMSGSYSTEM_nTipCount < 0)
        INSTANTMSGSYSTEM_nTipCount = 0;
    INSTANTMSGSYSTEM_nCount--;
    INSTANTMSG_Copy(&INSTANTMSGSYSTEM_pPool[INSTANTMSGSYSTEM_nCount], &INSTANTMSGSYSTEM_pPool[nSlot]);
    INSTANTMSG_Initialize(&INSTANTMSGSYSTEM_pPool[INSTANTMSGSYSTEM_nCount]);
    return 1;
}

/* 0x1f1f54 size 76 */
void INSTANTMSGSYSTEM_CopySlot(int nSrc, int nDst)
{
    if (INSTANTMSGSYSTEM_pPool != NULL)
        INSTANTMSG_Copy(&INSTANTMSGSYSTEM_pPool[nSrc], &INSTANTMSGSYSTEM_pPool[nDst]);
}

/* 0x1f1fa0 size 284 */
int INSTANTMSGSYSTEM_DestroySlot(unsigned nSlot)
{
    if (nSlot >= INSTANTMSGSYSTEM_nCount)
        return 0;
    INSTANTMSG_Destroy(&INSTANTMSGSYSTEM_pPool[nSlot]);
    return INSTANTMSGSYSTEM_RemoveSlot(nSlot);
}

/* 0x1f2128 size 132: the message that moves into a freed place is not looked at (sic) */
void INSTANTSYSTEM_DestroyType(int nType)
{
    unsigned i;

    for (i = 0; i < INSTANTMSGSYSTEM_nCount; i++)
        if (INSTANTMSGSYSTEM_pPool[i].nType == nType)
            INSTANTMSGSYSTEM_DestroySlot(i);
}

/* 0x1f21ac size 344 */
int INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nWait, int nFrames,
                         int nTextFlags, void *pChar)
{
    INSTANTMSG *pMsg;
    char *szCopy = NULL; /* PORT: unset in the original when there is no memory */
    unsigned i;

    if (INSTANTMSGSYSTEM_pPool == NULL) /* PORT: not checked in the original */
        return 0;
    UTIL_CopyText(&szCopy, (char *)szText, (unsigned)nTextFlags);
    for (i = 0; nType != INSTANTMSG_TIP && i < INSTANTMSGSYSTEM_nCount; i++) {
        pMsg = &INSTANTMSGSYSTEM_pPool[i];
        if (pMsg->nType == nType && (nType != INSTANTMSG_BALLOON || pChar == NULL || pMsg->pChar == pChar)) {
            INSTANTMSGSYSTEM_DestroySlot(i);
            break;
        }
    }
    pMsg = &INSTANTMSGSYSTEM_pPool[INSTANTMSGSYSTEM_AllocateSlot()];
    INSTANTMSGSYSTEM_nCount++;
    if (nType == INSTANTMSG_TIP)
        INSTANTMSGSYSTEM_nTipCount++;
    pMsg->nType = (uint8_t)nType;
    pMsg->nTextFlags = (uint8_t)nTextFlags;
    pMsg->szText = szCopy;
    pMsg->nWait = (int16_t)nWait;
    pMsg->nFrames = (uint8_t)nFrames;
    pMsg->nFrame = 0;
    pMsg->nX = (int16_t)x;
    pMsg->nY = (int16_t)y;
    pMsg->pChar = pChar;
    return 1;
}

/* 0x1f2304 size 156 */
void INSTANTMSGSYSTEM_Process(void)
{
    unsigned i;

    for (i = 0; i < INSTANTMSGSYSTEM_nCount; i++) {
        INSTANTMSG *pMsg = &INSTANTMSGSYSTEM_pPool[i];

        if (pMsg->nWait != 0)
            pMsg->nWait--;
        else if (pMsg->nFrame < pMsg->nFrames)
            pMsg->nFrame++;
        else
            INSTANTMSGSYSTEM_DestroySlot(i); /* the one moved here waits a frame (sic) */
    }
}

/* 0x1f23a0 size 132 */
void INSTANTMSGSYSTEM_Draw(void)
{
    unsigned i;

    for (i = 0; i < INSTANTMSGSYSTEM_nCount; i++) {
        const INSTANTMSG *pMsg = &INSTANTMSGSYSTEM_pPool[i];

        if (pMsg->nWait == 0 && pMsg->nFrame < pMsg->nFrames)
            INSTANTMSG_Draw(pMsg);
    }
}
