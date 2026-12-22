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
#include "game/item/act.h"
#include "game/item/item.h"
#include "game/sgl/grpx.h"

#ifdef __cplusplus
extern "C" {
#endif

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
int  IMGFONT_DrawNumber(int nNumber, int nFont, int x, int y, int nAlign, int nColor); /* its width */
/* nAlignH as GRP_DrawString; nAlignV 2 = centred on y, 4 = below y */
void MW_Graphic_DrawString(int64_t x, int64_t y, const char *szText, int64_t nAlignH,
                           int64_t nAlignV);
void MONEY_DrawWithUnit(int64_t nMoney, int x, int y);

/* ---- characters ------------------------------------------------------------ */
int CHAR_GetStatBase(const CHAR *pChar, int nStat);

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
