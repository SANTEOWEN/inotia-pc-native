/* shop_fallback.c - stand-ins for the foreign symbols of shop_extern.h until
 * their owners land. See cmake/inotia_fallback.cmake. Most draw
 * what the original draws, so that the shop screens can be judged. */
#include "game/shop/shop_extern.h"

#include <stddef.h>

#include "game/draw/imgsys.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/todo.h"
#include "game/ui/ui.h"
#include "game/ui/uiporting.h"

#ifndef INOTIA_HAVE_IMGFONT_GetStringLength
int IMGFONT_GetStringLength(const char *szText, int nFont)
{
    (void)szText;
    (void)nFont;
    INOTIA_TODO("IMGFONT_GetStringLength");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UINpc_pGameStateNpc
CHAR *UINpc_pGameStateNpc;
#endif

#ifndef INOTIA_HAVE_NPCTASKLIST_nSelectedID
uint16_t NPCTASKLIST_nSelectedID;
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateBaseControl
ControlObject *UIGameMenu_CreateBaseControl(ControlObject *pParent)
{
    ControlObject *pBase = UI_CreateGroupBaseControl(pParent, CalcResolutionWidth(), CalcResolutionHeight(),
                                                     SGL_GetScreenWidth(), SGL_GetScreenHeight());

    ControlObject_SetAnchor(pBase, CONTROL_ANCHOR(CONTROL_ANCHOR_CENTER, CONTROL_ANCHOR_CENTER));
    return pBase;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateMainControl
ControlObject *UIGameMenu_CreateMainControl(ControlObject *pParent)
{
    return UI_CreateGroupBaseControl(pParent, 0, 0x85, SGL_GetScreenWidth(), 0x1af);
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateSubControl
ControlObject *UIGameMenu_CreateSubControl(ControlObject *pParent)
{
    return UI_CreateGroupBaseControl(pParent, 0, 0, 0x199, 0x1af);
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_CreateMenuGroupControl
ControlObject *UIGameMenu_CreateMenuGroupControl(ControlObject *pParent)
{
    return UI_CreateGroupBaseControl(pParent, 0x76, 0, 0x310, 0x62); /* without the tabs */
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_InitBackButton
void UIGameMenu_InitBackButton(ControlObject *pButton)
{
    ControlObject_SetFocusType(pButton, 0);
    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(pButton, -CalcResolutionWidth(), 6, 0x4e, 0x56);
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_SetCurrentMenu
void UIGameMenu_SetCurrentMenu(ControlObject *pGroup, int nMenu)
{
    ControlObject_SetCursor(pGroup, nMenu);
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_GetShortcutMenuIndex
int UIGameMenu_GetShortcutMenuIndex(int64_t nCode)
{
    (void)nCode;
    return -1;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_OpenByIndex
int64_t UIGameMenu_OpenByIndex(int64_t nMenu)
{
    (void)nMenu;
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_ChangeNextMenu
void UIGameMenu_ChangeNextMenu(void)
{
    INOTIA_TODO("UIGameMenu_ChangeNextMenu");
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_ChangePrevMenu
void UIGameMenu_ChangePrevMenu(void)
{
    INOTIA_TODO("UIGameMenu_ChangePrevMenu");
}
#endif

#ifndef INOTIA_HAVE_UIGameMenu_DrawCharacterInfoValueBar
void UIGameMenu_DrawCharacterInfoValueBar(int x, int y, int64_t nWidth, int64_t nKind, int64_t nValue,
                                          int64_t nMax)
{
    const int nLoc = nKind == 2 ? 0x3f : nKind == 1 ? 0x3b : 0x37;
    int64_t nLength;

    if (nWidth < 15 || nValue == 0)
        return;
    nLength = nMax != 0 ? (nWidth - 14) * nValue / nMax : 0;
    if (nLength > nWidth - 14)
        nLength = nWidth - 14;
    GRPX_DrawPart(IMGSYS_GetGroup(0xf), x, y, IMGSYS_GetLoc(0xf, nLoc), 0, 1, 0);
    GRPX_DrawPartEx(IMGSYS_GetGroup(0xf), x + 7, y, 12, (int)nKind * 0x10 + 0x1b3, (int)nLength, 13, 0, 0, 0, 1, 0);
    GRPX_DrawPart(IMGSYS_GetGroup(0xf), x + 7 + (int)nLength, y, IMGSYS_GetLoc(0xf, nLoc + 2), 0, 1, 0);
}
#endif

#ifndef INOTIA_HAVE_CharacterInfo_DrawInfoValue
void CharacterInfo_DrawInfoValue(int64_t x, int64_t y, int nValue, int64_t nMax)
{
    GRPX_DrawStringWithFont("/", (int)x, (int)y, 2, 0);
    UIPorting_DrawNumber(nValue, (int)x - 7, (int)y, 1, 0);
    UIPorting_DrawNumber(nMax, (int)x + 6, (int)y, 0, 0);
}
#endif

#ifndef INOTIA_HAVE_CharacterInfo_DrawInfoValuePercent
void CharacterInfo_DrawInfoValuePercent(int64_t x, int64_t y, int64_t nValue, int64_t nMax)
{
    UIPorting_DrawNumberPercent(nMax != 0 ? nValue * 100 / nMax : 0, (int)x, (int)y, 0, 0);
}
#endif

#ifndef INOTIA_HAVE_UIEquip_DrawEquipBackground
void UIEquip_DrawEquipBackground(int x, int y, int w, int h, char bCorners)
{
    SGL_Texture *pImage = IMGSYS_GetGroup(0xf);
    int i;

    for (i = 0; i < 4; i++)
        GRPX_DrawPart(pImage, x + i % 2 * (w - 0x18), y + i / 2 * (h - 0x18), IMGSYS_GetLoc(0xf, 0xf + i), 0, 1, 0);
    GRPX_DrawPartEx(pImage, x + 0x18, y, 2, 2, w - 0x30, 0x18, 0, 0, 0, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + 0x18, y + h - 1, 2, 2, w - 0x30, 0x18, 0, 0, 0, 1, 0, 1);
    GRPX_DrawPartEx(pImage, x, y + 0x18, 2, 0x1d, 0x18, h - 0x30, 0, 0, 0, 1, 0);
    GRPX_DrawPartFlipEx(pImage, x + w - 1, y + 0x18, 2, 0x1d, 0x18, h - 0x30, 0, 0, 0, 1, 0, 0);
    GRPX_FillRectAlpha(x + 0x18, y + 0x18, w - 0x30, 0x56, (int)0xff000000, 0x3c);
    GRPX_FillRectAlpha(x + 0x18, y + 0x10b, w - 0x30, h - 0x123, (int)0xff000000, 0x3c);
    GRPX_FillRectAlpha(x + 0x18, y + 0x6e, 0x69, 0x9d, (int)0xff000000, 0x3c);
    GRPX_FillRectAlpha(x + 0x11e, y + 0x6e, w - 0x136, 0x9d, (int)0xff000000, 0x3c);
    (void)bCorners; /* ornaments of the equipment screen */
}
#endif

/* A class has a picture of 30 icons, then come two of 4 classes with 14 and
 * some more; 0x12fba0 and 0x12fad4 */
#ifndef INOTIA_HAVE_CONVERTSKILL_GetIconGroup
int CONVERTSKILL_GetIconGroup(unsigned n)
{
    if (n > 0xcb)
        return -1;
    if (n >= 200 || (n & 0xfe) == 0x58)
        return 0x23;
    if (n >= 0xc0)
        return 0x22;
    if (n >= 0xba)
        return 0x21;
    if (n >= 0xb4)
        return 0x20;
    return n >= 0x3c && n < 0x58 ? 0x22 : n >= 0x1e && n < 0x3c ? 0x21 : 0x20;
}
#endif

#ifndef INOTIA_HAVE_CONVERTSKILL_GetIconIndex
int CONVERTSKILL_GetIconIndex(unsigned n)
{
    static const struct {
        uint8_t nFirst, nLast;
        int16_t nAdd;
    } aRange[] = { { 0x0f, 0x1d, 4 },     { 0x1e, 0x2c, -0x1c }, { 0x2d, 0x3b, -0x18 }, { 0x3c, 0x4a, -0x38 },
                   { 0x4b, 0x57, -0x34 }, { 0x58, 0x59, -0x58 }, { 0xb4, 0xb7, -0xa5 }, { 0xb8, 0xb9, -0x96 },
                   { 0xba, 0xbb, -0xba }, { 0xbc, 0xbf, -0xab }, { 0xc0, 0xc3, -0xc0 }, { 0xc4, 0xc7, -0xb1 },
                   { 0xc8, 0xcb, -0xc6 } };
    unsigned i;

    if (n > 0xcb)
        return -1;
    for (i = 0; i < sizeof aRange / sizeof aRange[0]; i++) {
        if (n >= aRange[i].nFirst && n <= aRange[i].nLast)
            return (int)n + aRange[i].nAdd;
    }
    return (int)n;
}
#endif

#ifndef INOTIA_HAVE_SKILLINFO_Initialize
void SKILLINFO_Initialize(SKILLINFO *pInfo)
{
    pInfo->nFlags = 0;
    pInfo->nActID = 0;
    pInfo->nLevel = 0;
    pInfo->unk_5 = 0;
    pInfo->nMaxLevel = 4;
    pInfo->nNextLevel = 0;
}
#endif

#ifndef INOTIA_HAVE_t_inappitemsaveinfo
uint8_t t_inappitemsaveinfo;
#endif

#ifndef INOTIA_HAVE_TutorialMenuDescription
void TutorialMenuDescription(void)
{
    INOTIA_TODO("TutorialMenuDescription");
}
#endif
