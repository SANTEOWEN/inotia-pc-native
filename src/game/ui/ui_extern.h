/* ui_extern.h - functions and globals the UI framework uses that other modules
 * own and that have no header here yet. ui_fallback.c holds a stand-in for each;
 * CMake drops a stand-in as soon as another source file defines the symbol. */
#ifndef INOTIA_GAME_UI_EXTERN_H
#define INOTIA_GAME_UI_EXTERN_H

#include <stddef.h>
#include <stdint.h>

#include "game/core/core_extern.h"
#include "game/core/snasys.h"
#include "game/core/spr.h"
#include "game/sgl/grpx.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ITEM;

/* COLOR_nValue rows the UI uses */
enum {
    UICOLOR_BACKGROUND  = 0,
    UICOLOR_TEXT        = 1,
    UICOLOR_LABEL       = 21,
    UICOLOR_BUTTON_ON   = 25,
    UICOLOR_BUTTON      = 26,
    UICOLOR_QUEST_LINE  = 29
};

/* ---- keys (KEY_*): the key sets KEYSET_HasCodeImpl is asked about --------- */
enum {
    UIKEY_LEFT   = 0,
    UIKEY_RIGHT  = 1,
    UIKEY_UP     = 2,
    UIKEY_DOWN   = 3,
    UIKEY_OK     = 4,
    UIKEY_CANCEL = 0x13
};
extern int           KEY_nCode;
extern unsigned char KEY_bPressed;
extern unsigned char KEY_bReleased;
int  KEYSET_HasCodeImpl(int64_t nCode, intptr_t nKey);
void KEY_ResetReleased(void);

/* ---- events, states -------------------------------------------------------- */
void handleCletEventImpl(int nType, intptr_t nParam1, intptr_t nParam2);
extern void (*STATE_fpProcess)(void);
extern void (*STATE_fpResume)(void);
extern int64_t g_nGlobalFrame;
extern uint8_t tutorialdraw;
extern int64_t tutorialstate;

/* ---- texts ----------------------------------------------------------------- */
int         GetConfigLanguage(void);
const char *GetCharStringFromPlist(const char *szFile, const char *szKey, unsigned nLanguage);
const char *MEMORYTEXT_GetText(int nTextID);

/* ---- drawing --------------------------------------------------------------- */
SGL_Texture     *IMGSYS_GetGroup(int nImage);
const GRPX_PART *IMGSYS_GetLoc(int nImage, int nLoc);
void SPR_Draw(const SPR *pSpr, int x, int y);
void SPR_DrawPattern(const SPR *pSpr, int x, int y, int nWidth, int nHeight);
void SNASYS_DrawFrame(int nPack, int nFrame, int x, int y, int bMirror, int nAlpha);
void IMGFONT_DrawString(const char *szText, int nFont, int x, int y, int nAlign, int nColor);
void IMGFONT_DrawNumber(int nNumber, int nFont, int x, int y, int nAlign, int nColor);
/* nAlignH as GRP_DrawString; nAlignV 2 = centred on y, 4 = below y */
void MW_Graphic_DrawString(int64_t x, int64_t y, const char *szText, int64_t nAlignH,
                           int64_t nAlignV);
void MONEY_DrawWithUnit(int nMoney, int x, int y);

/* ---- items ----------------------------------------------------------------- */
void ITEM_DrawPorting(struct ITEM *pItem, int x, int y, int nAlpha, int bCount);
int  ITEMSYSTEM_GetRarity(const struct ITEM *pItem);

/* ITEM +0x1a, bits 0 and 1: ITEMSYSTEM's enchant marks that win over the rarity
 * colour. TODO: read the field once the ITEM struct has a header. */
#define UIITEM_FLAG_FIRST  1 /* red frame */
#define UIITEM_FLAG_SECOND 2 /* orange frame */
static inline unsigned UIITEM_GetFlags(const struct ITEM *pItem)
{
    const uint8_t *p = (const uint8_t *)pItem + 0x1a;

    return p[0] | (unsigned)p[1] << 8;
}

/* the ITEMDATABASE row */
static inline int UIITEM_GetID(const struct ITEM *pItem)
{
    const uint8_t *p = (const uint8_t *)pItem + 8;

    return (p[0] | p[1] << 8) >> 6;
}

int         ITEM_IsRealBroken(const struct ITEM *pItem);
void        ITEM_GetName(const struct ITEM *pItem, char *szOut); /* 256 bytes */
int         ITEM_GetSellPrice(const struct ITEM *pItem);
int         ITEM_GetBuyPrice(const struct ITEM *pItem);
const char *ITEMSYSTEM_GetSimpleName(int nItemID);
int         ITEMSYSTEM_GetEquipLevel(int nItemID);
int         ITEMSYSTEM_FindDescID(int nItemID); /* ITEMDESCBASE row, or -1 */

/* ---- characters, skills ---------------------------------------------------- */
int CHAR_GetStatBase(void *pChar, int nStat);
int ACTSYSTEM_FindDescID(int nActID); /* SKILLDESCBASE row */

/* CHAR +0xd and +0xe. TODO: as UIITEM_GetFlags */
static inline int UICHAR_GetClass(const void *pChar)
{
    return ((const uint8_t *)pChar)[0xd] & 0x1f;
}
static inline int UICHAR_GetLevel(const void *pChar)
{
    return ((const uint8_t *)pChar)[0xe];
}

/* ---- other screens --------------------------------------------------------- */
struct ControlObject;
void UISkill_DrawDescAbility(void *pSkill, int64_t x, int64_t y, int64_t w, int64_t nLineHeight);
void UIInApp_DrawDescGemPrice(void);
void UIGameMenu_AddButtonToGroup(struct ControlObject *pGroup, struct ControlObject **ppButton,
                                 int64_t (*fpExecute)(struct ControlObject *pControl));

/* ---- system ---------------------------------------------------------------- */
void    SOUNDSYSTEM_Play(int nEffect);
void    Massert_Check(int bOK, int nLine, const char *szFile, const char *szDesc);
/* 14 = TERMSVCOPT, the touch screen property; 0 or a negative error */
int64_t C2S_System_GetSystemProperty(int64_t nProperty, char *szOut, uint64_t nSize);
int     CalcResolutionWidth(void); /* half of what the screen is wider than 960 */
void    UIWithdrawal_ButtonOKBeginPopup(intptr_t nParam);
void    jOpenActivity(void);
void    jCloseActivity(void);

#ifdef __cplusplus
}
#endif
#endif
