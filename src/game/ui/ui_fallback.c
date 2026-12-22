/* ui_fallback.c - link-time stand-ins for what ui_extern.h declares; each is
 * compiled out as soon as another source file defines the symbol. Not
 * decompiled code, except OpenActivity and CloseActivity. */
#include "game/todo.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"

#ifndef INOTIA_HAVE_KEY_nCode
int KEY_nCode;
#endif
#ifndef INOTIA_HAVE_KEY_bPressed
unsigned char KEY_bPressed;
#endif
#ifndef INOTIA_HAVE_KEY_bReleased
unsigned char KEY_bReleased;
#endif
#ifndef INOTIA_HAVE_KEYSET_HasCodeImpl
/* The phone key codes of the few sets the UI uses. */
int KEYSET_HasCodeImpl(int64_t nCode, intptr_t nKey)
{
    switch (nKey) {
    case UIKEY_LEFT:
        return nCode == -3 || nCode == '4';
    case UIKEY_RIGHT:
        return nCode == -4 || nCode == '6';
    case UIKEY_UP:
        return nCode == -1 || nCode == '2';
    case UIKEY_DOWN:
        return nCode == -2 || nCode == '8';
    case UIKEY_OK:
        return nCode == -5 || nCode == '5';
    case UIKEY_CANCEL:
        return nCode == -16;
    default:
        return 0;
    }
}
#endif
#ifndef INOTIA_HAVE_KEY_ResetReleased
void KEY_ResetReleased(void) { KEY_bReleased = 0; }
#endif
#ifndef INOTIA_HAVE_handleCletEventImpl
void handleCletEventImpl(int nType, intptr_t nParam1, intptr_t nParam2)
{
    (void)nType;
    (void)nParam1;
    (void)nParam2;
    INOTIA_TODO("handleCletEventImpl");
}
#endif
#ifndef INOTIA_HAVE_STATE_fpProcess
void (*STATE_fpProcess)(void);
#endif
#ifndef INOTIA_HAVE_STATE_fpResume
void (*STATE_fpResume)(void);
#endif
#ifndef INOTIA_HAVE_g_nGlobalFrame
int64_t g_nGlobalFrame;
#endif
#ifndef INOTIA_HAVE_tutorialdraw
uint8_t tutorialdraw;
#endif
#ifndef INOTIA_HAVE_tutorialstate
int64_t tutorialstate;
#endif

#ifndef INOTIA_HAVE_GetConfigLanguage
int GetConfigLanguage(void) { return 0; } /* English */
#endif
#ifndef INOTIA_HAVE_GetCharStringFromPlist
const char *GetCharStringFromPlist(const char *szFile, const char *szKey, unsigned nLanguage)
{
    (void)szFile;
    (void)nLanguage;
    INOTIA_TODO("GetCharStringFromPlist");
    return szKey;
}
#endif
#ifndef INOTIA_HAVE_MEMORYTEXT_GetText
const char *MEMORYTEXT_GetText(int nTextID)
{
    (void)nTextID;
    INOTIA_TODO("MEMORYTEXT_GetText");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_IMGSYS_GetGroup
SGL_Texture *IMGSYS_GetGroup(int nImage)
{
    (void)nImage;
    INOTIA_TODO("IMGSYS_GetGroup");
    return NULL;
}
#endif
#ifndef INOTIA_HAVE_IMGSYS_GetLoc
const GRPX_PART *IMGSYS_GetLoc(int nImage, int nLoc)
{
    static const GRPX_PART part;

    (void)nImage;
    (void)nLoc;
    INOTIA_TODO("IMGSYS_GetLoc");
    return &part;
}
#endif
#ifndef INOTIA_HAVE_SPR_Draw
void SPR_Draw(const SPR *pSpr, int x, int y)
{
    (void)pSpr;
    (void)x;
    (void)y;
    INOTIA_TODO("SPR_Draw");
}
#endif
#ifndef INOTIA_HAVE_SPR_DrawPattern
void SPR_DrawPattern(const SPR *pSpr, int x, int y, int nWidth, int nHeight)
{
    (void)pSpr;
    (void)x;
    (void)y;
    (void)nWidth;
    (void)nHeight;
    INOTIA_TODO("SPR_DrawPattern");
}
#endif
#ifndef INOTIA_HAVE_SNASYS_DrawFrame
void SNASYS_DrawFrame(int nPack, int nFrame, int x, int y, int bMirror, int nAlpha)
{
    (void)nPack;
    (void)nFrame;
    (void)x;
    (void)y;
    (void)bMirror;
    (void)nAlpha;
    INOTIA_TODO("SNASYS_DrawFrame");
}
#endif
#ifndef INOTIA_HAVE_IMGFONT_DrawString
void IMGFONT_DrawString(const char *szText, int nFont, int x, int y, int nAlign, int nColor)
{
    (void)szText;
    (void)nFont;
    (void)x;
    (void)y;
    (void)nAlign;
    (void)nColor;
    INOTIA_TODO("IMGFONT_DrawString");
}
#endif
#ifndef INOTIA_HAVE_IMGFONT_DrawNumber
void IMGFONT_DrawNumber(int nNumber, int nFont, int x, int y, int nAlign, int nColor)
{
    (void)nNumber;
    (void)nFont;
    (void)x;
    (void)y;
    (void)nAlign;
    (void)nColor;
    INOTIA_TODO("IMGFONT_DrawNumber");
}
#endif
#ifndef INOTIA_HAVE_MW_Graphic_DrawString
void MW_Graphic_DrawString(int64_t x, int64_t y, const char *szText, int64_t nAlignH,
                           int64_t nAlignV)
{
    (void)x;
    (void)y;
    (void)szText;
    (void)nAlignH;
    (void)nAlignV;
    INOTIA_TODO("MW_Graphic_DrawString");
}
#endif
#ifndef INOTIA_HAVE_MONEY_DrawWithUnit
void MONEY_DrawWithUnit(int nMoney, int x, int y)
{
    (void)nMoney;
    (void)x;
    (void)y;
    INOTIA_TODO("MONEY_DrawWithUnit");
}
#endif

#ifndef INOTIA_HAVE_ITEM_DrawPorting
void ITEM_DrawPorting(struct ITEM *pItem, int x, int y, int nAlpha, int bCount)
{
    (void)pItem;
    (void)x;
    (void)y;
    (void)nAlpha;
    (void)bCount;
    INOTIA_TODO("ITEM_DrawPorting");
}
#endif
#ifndef INOTIA_HAVE_ITEMSYSTEM_GetRarity
int ITEMSYSTEM_GetRarity(const struct ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEMSYSTEM_GetRarity");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_SOUNDSYSTEM_Play
void SOUNDSYSTEM_Play(int nEffect)
{
    (void)nEffect;
    INOTIA_TODO("SOUNDSYSTEM_Play");
}
#endif
#ifndef INOTIA_HAVE_Massert_Check
/* The original halts and shows the message on screen. */
void Massert_Check(int bOK, int nLine, const char *szFile, const char *szDesc)
{
    if (!bOK)
        CS_knlPrintk("ASSERT %s:%d %s\n", szFile, nLine, szDesc);
}
#endif
#ifndef INOTIA_HAVE_C2S_System_GetSystemProperty
int64_t C2S_System_GetSystemProperty(int64_t nProperty, char *szOut, uint64_t nSize)
{
    if (nProperty != 14)
        return -4;
    return CS_knlGetSystemProperty("TERMSVCOPT", szOut, nSize) == 0 ? 0 : -4;
}
#endif
#ifndef INOTIA_HAVE_CalcResolutionWidth
int CalcResolutionWidth(void) { return (SGL_GetScreenWidth() - 960) / 2; }
#endif
#ifndef INOTIA_HAVE_UIWithdrawal_ButtonOKBeginPopup
void UIWithdrawal_ButtonOKBeginPopup(intptr_t nParam)
{
    (void)nParam;
    INOTIA_TODO("UIWithdrawal_ButtonOKBeginPopup");
}
#endif

/* Real bodies: guarded because the Hive Hub module (game/sys/hub.c) also
 * claims them. */
#ifndef INOTIA_HAVE_OpenActivity
/* 0x12c658 size 24 */
int OpenActivity(void)
{
    jOpenActivity();
    return 0;
}
#endif
#ifndef INOTIA_HAVE_CloseActivity
/* 0x12c670 size 4 */
void CloseActivity(void)
{
    jCloseActivity();
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStatBase
int CHAR_GetStatBase(void *pChar, int nStat)
{
    (void)pChar;
    (void)nStat;
    INOTIA_TODO("CHAR_GetStatBase");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_IsRealBroken
int ITEM_IsRealBroken(const struct ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_IsRealBroken");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetName
void ITEM_GetName(const struct ITEM *pItem, char *szOut)
{
    (void)pItem;
    szOut[0] = '\0';
    INOTIA_TODO("ITEM_GetName");
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetSellPrice
int ITEM_GetSellPrice(const struct ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_GetSellPrice");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEM_GetBuyPrice
int ITEM_GetBuyPrice(const struct ITEM *pItem)
{
    (void)pItem;
    INOTIA_TODO("ITEM_GetBuyPrice");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_GetSimpleName
const char *ITEMSYSTEM_GetSimpleName(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("ITEMSYSTEM_GetSimpleName");
    return "";
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_GetEquipLevel
int ITEMSYSTEM_GetEquipLevel(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("ITEMSYSTEM_GetEquipLevel");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_ITEMSYSTEM_FindDescID
int ITEMSYSTEM_FindDescID(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("ITEMSYSTEM_FindDescID");
    return -1;
}
#endif

#ifndef INOTIA_HAVE_ACTSYSTEM_FindDescID
int ACTSYSTEM_FindDescID(int nActID)
{
    (void)nActID;
    INOTIA_TODO("ACTSYSTEM_FindDescID");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UISkill_DrawDescAbility
void UISkill_DrawDescAbility(void *pSkill, int64_t x, int64_t y, int64_t w, int64_t nLineHeight)
{
    (void)pSkill;
    (void)x;
    (void)y;
    (void)w;
    (void)nLineHeight;
    INOTIA_TODO("UISkill_DrawDescAbility");
}
#endif

#ifndef INOTIA_HAVE_UIInApp_DrawDescGemPrice
void UIInApp_DrawDescGemPrice(void)
{
    INOTIA_TODO("UIInApp_DrawDescGemPrice");
}
#endif

/* 0x15d360 size 52 */
#ifndef INOTIA_HAVE_UIGameMenu_AddButtonToGroup
void UIGameMenu_AddButtonToGroup(ControlObject *pGroup, ControlObject **ppButton, CONTROL_EXECUTEPROC fpExecute)
{
    *ppButton = ControlButton_Create(pGroup, fpExecute);
    TouchHandle_UnuseControlEventMove(*ppButton);
    ControlObject_SetControlEventCallType(*ppButton, CONTROL_CALL_ON_RELEASE);
}
#endif
