/* UIMainMenu_*: back button and class description of the main menu's screens. */
#include <stdio.h>

#include "game/data/tables.h"
#include "game/sgl/grp.h"
#include "game/sgl/sgl.h"
#include "game/todo.h"
#include "game/ui/textctrl.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uimainmenu.h"

#define IMAGE_MAINMENU  0x58
#define LOC_BACK        17
#define LOC_BACK_GLOW   11
#define LOC_TITLE_CLASS 19
#define LOC_TITLE_STATS 20
#define LOC_BOX_LEFT    21
#define LOC_BOX_RIGHT   22

#define STAT_COUNT      5

static int64_t     g_nClassDescCtrl = -1; /* 0x2d79c8 TEXTCTRLSYSTEM2 index */
static const char *g_szClassDesc;         /* 0x302e90 */

static void MainMenu_DrawLoc(int nLoc, int x, int y, int nMode)
{
    GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_MAINMENU), x, y, IMGSYS_GetLoc(IMAGE_MAINMENU, nLoc),
                  GRPX_ALIGN_LEFT, nMode, 0);
}

/* 0x160470 size 236 */
void UIMainMenu_DrawBackButton(ControlObject *pButton)
{
    const CONTROLBUTTON *pData = ControlObject_GetData(pButton);
    UIRECT rect = ControlObject_GetAbsoluteRect(pButton);

    MainMenu_DrawLoc(LOC_BACK, (int)rect.nX, (int)rect.nY + 6, 1);
    if (pData->nState == CONTROLBUTTON_PRESSED)
        MainMenu_DrawLoc(LOC_BACK_GLOW, (int)rect.nX, (int)rect.nY + 14, 2);
}

/* 0x16055c size 144 */
void UIMainMenu_InitBackButton(ControlObject *pButton)
{
    ControlObject_SetFocusType(pButton, 0);
    ControlObject_SetControlEventCallType(pButton, CONTROL_CALL_ON_RELEASE);
    ControlObject_SetRect(pButton, 0, 0, 100, 100);
    ControlButton_SetDrawType(pButton, 5);
    ControlButton_SetDrawProc(pButton, UIMainMenu_DrawBackButton);
}

/* 0x1f2424 size 684: not called by anything; needs the CHAR and SAVESLOT
 * layouts */
void UIMainMenu_DrawSaveSlotButtons(ControlObject *pParent)
{
    (void)pParent;
    INOTIA_TODO("UIMainMenu_DrawSaveSlotButtons");
}

/* 0x1f26d0 size 120: not called by anything */
void UIMainMenu_DrawSaveSlotChar(int x, int y, void *pChar)
{
    (void)x;
    (void)y;
    (void)pChar;
    INOTIA_TODO("UIMainMenu_DrawSaveSlotChar");
}

/* 0x1f2748 size 232 */
void UIMainMenu_SetClassDesc(int64_t nClass)
{
    g_szClassDesc = MEMORYTEXT_GetText(CHARCLASSBASE_GET(nClass)->nDescText);
    if (g_szClassDesc == NULL)
        return;
    if (g_nClassDescCtrl < 0) {
        g_nClassDescCtrl = TEXTCTRLSYSTEM2_Allocate();
        if (g_nClassDescCtrl < 0)
            return;
    }
    TEXTCTRL2_Set(&TEXTCTRLSYSTEM2_pPool[g_nClassDescCtrl], g_szClassDesc, 622, 0, 4, 2,
                  TEXTCTRL2_UNLIMITED, GRP_procGetPixelFromRGB(0xff, 0xff, 0xff), 1);
}

/* 0x1f2830 size 48 */
void UIMainMenu_FreeClassDesc(void)
{
    if (g_nClassDescCtrl < 0)
        return;
    TEXTCTRLSYSTEM2_Free((unsigned)g_nClassDescCtrl);
    g_nClassDescCtrl = -1;
}

/* 0x1f2860 size 276 */
void UIMainMenu_DrawClassDescBack(void)
{
    int nLeft = CalcResolutionWidth();
    int nBottom = SGL_GetScreenHeight();

    GRPX_FillRectRGBAlpha(nLeft + 42, nBottom - 176, 699, 174, 0, 0, 0, 40);
    MainMenu_DrawLoc(LOC_TITLE_CLASS, nLeft + 71, nBottom - 184, 1);
    MainMenu_DrawLoc(LOC_BOX_LEFT, nLeft + 32, nBottom - 185, 1);
    MainMenu_DrawLoc(LOC_BOX_RIGHT, nLeft + 712, nBottom - 185, 1);
}

/* 0x1f2974 size 72 */
void UIMainMenu_DrawClassDesc(void)
{
    if (g_nClassDescCtrl < 0) /* PORT: check */
        return;
    TEXTCTRL2_Draw(&TEXTCTRLSYSTEM2_pPool[g_nClassDescCtrl], CalcResolutionWidth() + 80,
                   SGL_GetScreenHeight() - 155);
}

/* 0x1f29bc size 308 */
void UIMainMenu_DrawAbilityBack(void)
{
    int nRight = SGL_GetScreenWidth() - CalcResolutionWidth();
    int nBottom = SGL_GetScreenHeight();

    GRPX_FillRectRGBAlpha(nRight - 193, nBottom - 176, 151, 174, 0, 0, 0, 40);
    MainMenu_DrawLoc(LOC_TITLE_STATS, nRight - 164, nBottom - 185, 1);
    MainMenu_DrawLoc(LOC_BOX_LEFT, nRight - 203, nBottom - 186, 1);
    MainMenu_DrawLoc(LOC_BOX_RIGHT, nRight - 72, nBottom - 186, 1);
}

/* 0x1f2af0 size 332 */
void UIMainMenu_DrawAbility(void *pChar)
{
    int  nRight = SGL_GetScreenWidth() - CalcResolutionWidth();
    int  y = SGL_GetScreenHeight() - 158;
    char szValue[32];
    int  i;

    for (i = 0; i < STAT_COUNT; i++) {
        snprintf(szValue, sizeof(szValue), "%d", CHAR_GetStatBase(pChar, i));
        GRPX_SetFontColorFromRGB(0x98, 0x98, 0x98);
        GRPX_DrawStringWithFont(MEMORYTEXT_GetText(STATUSINFOBASE_GET(i)->nShortText), nRight - 178,
                                y, GRPX_ALIGN_LEFT, 1);
        GRPX_SetFontColorFromRGB(0xff, 0xff, 0xff);
        GRPX_DrawStringWithFont(szValue, nRight - 66, y, GRPX_ALIGN_RIGHT, 1);
        y += (int)GRPX_GetFontSize(1) + 5;
    }
}
