/* The scene SAVESLOT: the save slots (PORT: six, four in the original) behind START. A plate grows open,
 * then the party, level, class and map of each slot appear. An empty slot leads
 * to the class selection, a used one into the game. */
#include <stddef.h>
#include <stdio.h>

#include "game/char/char.h"
#include "game/char/player.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/menu/heroface.h"
#include "game/menu/menu.h"
#include "game/menu/menu_extern.h"
#include "game/sgl/sgl.h"
#include "game/state/gameloader.h"
#include "game/state/state.h"
#include "game/sys/hub.h"
#include "game/sys/key.h"
#include "game/sys/heroname.h"
#include "game/sys/memorytext.h"
#include "game/sys/soundsystem.h"
#include "game/ui/popup.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/uimainmenu.h"

#define HERO_SIZE 122 /* PORT: the head in a slot */
#define HERO_X    (-0xdc + 38) /* from the middle of the slot */
#define MERCENARY_SIZE 104 /* PORT: the heads beside it */
#define MERCENARY_STEP 82  /* from the middle of his to the middle of theirs */
#define IMAGE IMGSYS_UI_TITLESLOT_01
_Static_assert(IMAGE == 0x58, "IMGSYS_UI_TITLESLOT_01");

/* Locs of the image (names invented) */
enum {
    LOC_PLATE = 0,
    LOC_PLATE_LEFT = 1,
    LOC_PLATE_RIGHT = 2,
    LOC_EMPTY = 3,
    LOC_DELETE = 4,
    LOC_DELETE_ON = 10
};

#define GROUP_WIDTH    0x29c
#define SCROLL_WIDTH   0x2a8
#define SLOT_X         0x11
#define SLOT_STEP      0xa6 /* from one slot to the next */
#define CONTENT_HEIGHT (0x12 + SAVE_SLOT_COUNT * SLOT_STEP) /* 0x2aa for 4 slots */
#define SLOT_WIDTH     0x27a
#define SLOT_HEIGHT    0x96
#define PLATE_BORDER   0x11 /* the plate is larger than its button */
#define PLATE_HEIGHT   0xb8

#define TEXTDATA_DELETE_SLOT 0xd
#define TEXTDATA_SLOT_INFO   0xab

static int64_t s_nScreenW;                              /* 0x3042d0 */
static int64_t s_nScreenH;                              /* 0x3042d8 */
static int64_t s_nViewHeight;                           /* 0x2d79d8 */
static ControlObject *s_pRoot;                          /* 0x3042e0 */
static ControlObject *s_pGroup;                         /* 0x3042e8 */
static ControlObject *s_pBack;                          /* 0x3042f0 */
static ControlObject *s_pScroll;                        /* 0x3042f8 */
static ControlObject *s_pTarget;                        /* 0x304300 */
static ControlObject *s_apDelete[SAVE_SLOT_COUNT];      /* 0x304308 */
static UI_BUTTON_NODE s_aDeleteNode[SAVE_SLOT_COUNT];   /* 0x304328 */
static ControlObject *s_apSlot[SAVE_SLOT_COUNT];        /* 0x3043c8 */
static UI_BUTTON_GRAPH s_Graph;                         /* 0x3043f8 */
static UI_BUTTON_NODE s_aSlotNode[SAVE_SLOT_COUNT];     /* 0x304410 */

/* The opening of the plates */
static uint8_t g_bSaveSlot_DrawOk;   /* it has finished; input works */
static uint8_t g_bSaveSlot_SlotInfo; /* the first visit's message was shown */
static int     g_nSaveSlotTick;
static int     g_nSaveSlot_Width;
static int     g_nSaveSlot_GrowWidth;

/* ---- where things are ---------------------------------------------------------- */

/* The slot of a slot button or delete button, or -1 (inlined in the original,
 * names invented). The delete buttons are the first children of the group. */
static int SaveSlot_GetSlotOfButton(const ControlObject *pControl)
{
    const int64_t nSlot = pControl == NULL ? -1 : UI_GetChildIndex(pControl, s_pTarget) - SAVE_SLOT_COUNT;

    return nSlot >= 0 && nSlot < SAVE_SLOT_COUNT ? (int)nSlot : -1;
}
static int SaveSlot_GetSlotOfDelete(const ControlObject *pControl)
{
    const int64_t nSlot = pControl == NULL ? -1 : UI_GetChildIndex(pControl, s_pTarget);

    return nSlot >= 0 && nSlot < SAVE_SLOT_COUNT ? (int)nSlot : -1;
}

/* Rects of all but the buttons, which move with the target group (inlined,
 * name invented) */
static void SaveSlot_Layout(void)
{
    int nStep;

    s_nScreenW = SGL_GetScreenWidth();
    s_nScreenH = SGL_GetScreenHeight();
    s_nViewHeight = (s_nScreenH > 0x2c2 ? 0x2c2 : s_nScreenH < 0x112 ? 0x112 : s_nScreenH) - 0x18;
    ControlObject_SetRect(s_pRoot, 0, 0, s_nScreenW, s_nScreenH);
    ControlObject_SetRect(s_pGroup, (s_nScreenW - GROUP_WIDTH) / 2, (s_nScreenH - s_nViewHeight) / 2,
                          GROUP_WIDTH, s_nViewHeight);
    ControlObject_SetRect(s_pScroll, 0, 0, SCROLL_WIDTH, s_nViewHeight);
    nStep = (int)(CONTENT_HEIGHT - s_nViewHeight);
    nStep = nStep > SLOT_STEP ? SLOT_STEP : nStep < 1 ? 1 : nStep;
    ControlScroll_SetOption(s_pScroll, CONTENT_HEIGHT, nStep);
    ControlScroll_SetMinVariation(s_pScroll, 12);
    ControlScroll_SetBarData(s_pScroll, 0x2ae, 0x11, s_nViewHeight - 0x22);
}

/* A valid scroll position near nPos (inlined, name invented) */
static int64_t SaveSlot_ClampPos(const CONTROLSCROLL *pData, int64_t nPos)
{
    const int64_t nMin = pData->nViewSize - pData->nContentSize;

    if (nMin >= 0 || nPos > 0)
        return 0;
    return nPos < nMin ? nMin : nPos;
}

/* Stops the scrolling at nPos (inlined, name invented) */
static void SaveSlot_SetScrollPos(int64_t nPos)
{
    CONTROLSCROLL *pData = ControlObject_GetData(s_pScroll);
    UIRECT rect;

    if (pData == NULL || s_pTarget == NULL)
        return;
    pData->nState = CONTROLSCROLL_IDLE;
    pData->bProcessed = 0;
    pData->nDelta = 0;
    pData->nVelocity = 0;
    pData->nPos = SaveSlot_ClampPos(pData, nPos);
    rect = ControlObject_GetRelativeRect(s_pTarget);
    ControlObject_SetPoint(s_pTarget, rect.nX, pData->nPos);
}

/* 0x20601c size 324: scrolls a slot into view (name invented) */
static void SaveSlot_ShowSlot(int nSlot)
{
    const CONTROLSCROLL *pData;
    int64_t nPos;

    if (s_pScroll == NULL || (pData = ControlObject_GetData(s_pScroll)) == NULL)
        return;
    nPos = SaveSlot_ClampPos(pData, pData->nPos);
    if (nSlot >= 0 && nSlot < SAVE_SLOT_COUNT) {
        if (nPos + nSlot * SLOT_STEP < 0)
            nPos = -nSlot * SLOT_STEP;
        else if (nPos + nSlot * SLOT_STEP + PLATE_HEIGHT > pData->nViewSize)
            nPos = pData->nViewSize - (nSlot * SLOT_STEP + PLATE_HEIGHT);
        nPos = SaveSlot_ClampPos(pData, nPos);
    }
    if (nPos != pData->nPos)
        SaveSlot_SetScrollPos(nPos);
}

/* 0x206160 size 76 (name invented) */
static void SaveSlot_ShowSelected(void)
{
    if (s_Graph.pCurrent != NULL)
        SaveSlot_ShowSlot(SaveSlot_GetSlotOfButton(s_Graph.pCurrent->pControl));
}

/* A click counts when at least a third of the button is in view (inlined, name
 * invented) */
static int SaveSlot_IsClickable(const ControlObject *pControl)
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const UIRECT view = ControlObject_GetAbsoluteRect(s_pScroll);
    const int64_t nTop = rect.nY > view.nY ? rect.nY : view.nY;
    const int64_t nEnd = rect.nY + rect.nH < view.nY + view.nH ? rect.nY + rect.nH : view.nY + view.nH;

    return nEnd > nTop && (nEnd - nTop) * 3 >= rect.nH;
}

/* ---- the slots of a button --------------------------------------------------------- */

/* 0x205c40 size 92: the members of the party other than the hero, nIndex 0 or 1 */
static struct CHAR *SAVESLOT_GetMercenary(const SAVESLOT *pSlot, unsigned nIndex)
{
    if (pSlot == NULL || nIndex > 1)
        return NULL;
    return pSlot->pChar[nIndex < pSlot->nHero ? nIndex : nIndex + 1];
}

/* 0x205c9c size 36 */
static struct CHAR *SAVESLOT_GetHero(const SAVESLOT *pSlot)
{
    return pSlot == NULL || pSlot->nHero >= PARTY_MAX ? NULL : pSlot->pChar[pSlot->nHero];
}

/* 0x205b1c size 292: nPlace 0 left, 1 right of the hero, 2 the hero */
static void SAVESLOT_DrawCharacter(const struct CHAR *pChar, int nPlace, int x, int y)
{
    int nPortrait, nWidth;

    if (pChar == NULL)
        return;
    if (nPlace != 2 && /* PORT: the head the mercenary has in the game */
        HEROFACE_DrawMember(pChar, x + HERO_X + (HERO_SIZE - MERCENARY_SIZE) / 2 +
                            (nPlace == 0 ? -MERCENARY_STEP : MERCENARY_STEP), y - MERCENARY_SIZE, MERCENARY_SIZE, 0, 0, 0))
        return;
    nPortrait = UIPortrait_GetPortChar(pChar, PORTRAIT_SLOT);
    if (nPortrait == -1)
        nPortrait = UIPortrait_GetPortClass(pChar->nClass, PORTRAIT_SLOT);
    if (nPortrait == -1)
        return;
    nWidth = UIPortrait_GetWidth(nPortrait, PORTRAIT_SLOT);
    if (nPlace == 1)
        x += nWidth / 2 - 200;
    else
        x -= 0xdc + (nPlace == 0 ? nWidth / 2 : 0);
    if (UIPortrait_GetNpcPortraitIndex(pChar) < 0)
        UIPortrait_DrawPortClass(pChar->nClass, x, y + 3, PORTRAIT_SLOT, GRPX_ALIGN_LEFT);
    else
        UIPortrait_DrawPortChar(pChar, x, y + 3, PORTRAIT_SLOT, GRPX_ALIGN_LEFT);
}

/* 0x205cc0 size 672: nTransparency in percent */
static void SAVESLOT_DrawSlotText(int nSlot, int x, int y, unsigned nColor, int nTransparency)
{
    const SAVESLOT *pSlot = SAVE_GetSaveSlot((unsigned)nSlot);
    const struct CHAR *pHero;
    const int nFont = (int)GRPX_GetFontHeight(1);
    char szText[128];

    if (pSlot == NULL)
        return;
    GRPX_SetFontColor(nColor);
    if (pSlot->nState == SAVESLOT_EMPTY) {
        MENU_DrawLoc(IMAGE, LOC_EMPTY, x, y - 10, GRPX_ALIGN_CENTER, 1);
        return;
    }
    pHero = SAVESLOT_GetHero(pSlot);
    GRPX_SetFontAlpha(100 - nTransparency);
    if (pSlot->nState != SAVESLOT_USED) {
        snprintf(szText, sizeof szText, "ERROR(%d%d)", UTIL_GetBitValue(pSlot->nError, 5, 3),
                 UTIL_GetBitValue(pSlot->nError, 2, 0));
        GRPX_DrawStringWithFont(szText, x, y - nFont / 2, GRPX_ALIGN_CENTER, 1);
    } else if (pHero == NULL) {
        GRPX_DrawStringWithFont("UNKNOWN", x, y - nFont / 2, GRPX_ALIGN_CENTER, 1);
    } else {
        x += 0x87;
        y -= nFont * 2;
        if (pSlot->bMaster) { /* PORT */
            y += 14;
            GRPX_SetFontColorFromRGB(0xff, 0xb3, 0x47);
            GRPX_DrawStringWithFont("MASTER MODE", x, y - nFont - 4, GRPX_ALIGN_CENTER, 1);
            GRPX_SetFontColor(nColor);
        }
        /* PORT: the name; the level and the class are a line each in the original */
        GRPX_DrawStringWithFont(pSlot->szHeroName[0] != '\0' ? pSlot->szHeroName : CHAR_GetName(pHero), x, y,
                                GRPX_ALIGN_CENTER, 1);
        y += nFont + 4;
        snprintf(szText, sizeof szText, "LV.%d  %s", pHero->nLevel,
                 MEMORYTEXT_GetText(CHARCLASSBASE_GET(pHero->nClass)->nNameText));
        GRPX_DrawStringWithFont(szText, x, y, GRPX_ALIGN_CENTER, 1);
        y += nFont + 2;
        GRPX_SetFontColor(0xff9ecbe2);
        /* PORT: a few places have the hero's name */
        HERONAME_Replace(szText, sizeof szText, MEMORYTEXT_GetText(MAPINFOBASE_GET(pSlot->nMapID)->nNameText),
                         pSlot->szHeroName);
        GRPX_DrawStringWithFont(szText, x, y, GRPX_ALIGN_CENTER, 1);
    }
    GRPX_SetFontAlpha(100);
}

/* 0x204e54 size 716 */
static void SaveSlot_DrawSlotButton(ControlObject *pControl)
{
    const int nSlot = SaveSlot_GetSlotOfButton(pControl);
    const SAVESLOT *pSlot = SAVE_GetSaveSlot((unsigned)nSlot);
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int nX = (int)rect.nX, nY = (int)rect.nY, nW = (int)rect.nW, nH = (int)rect.nH;
    const int nMidX = nX + nW / 2;
    const GRPX_PART *pPlate = IMGSYS_GetLoc(IMAGE, LOC_PLATE);

    GRPX_DrawPartEx(IMGSYS_GetGroup(IMAGE), nX - PLATE_BORDER, nY - PLATE_BORDER, pPlate->nSrcX,
                    pPlate->nSrcY, g_nSaveSlot_GrowWidth, pPlate->nHeight, 0, 0, GRPX_ALIGN_LEFT, 1, 0);
    if (g_bSaveSlot_DrawOk) {
        if (MENU_IsPressed(pControl))
            GRPX_FillRectRGBAlpha(nX + 6, nY + 6, nW - 12, nH - 12, 0x9b, 0, 0, 0x4b);
        SAVESLOT_DrawCharacter(SAVESLOT_GetMercenary(pSlot, 0), 0, nMidX, nY + nH - 9);
        SAVESLOT_DrawCharacter(SAVESLOT_GetMercenary(pSlot, 1), 1, nMidX, nY + nH - 9);
        if (pSlot == NULL || SAVESLOT_GetHero(pSlot) == NULL ||
            !HEROFACE_Draw(SAVESLOT_GetHero(pSlot), pSlot->aHeroStyle, nMidX + HERO_X, nY + nH - 9 - HERO_SIZE,
                           HERO_SIZE, 0, 0, 0)) /* PORT: the head as the player made it */
            SAVESLOT_DrawCharacter(SAVESLOT_GetHero(pSlot), 2, nMidX, nY + nH - 9);
        SAVESLOT_DrawSlotText(nSlot, nMidX, nY + nH / 2 + 10, 0xffffffff, 0);
    }
    MENU_DrawLoc(IMAGE, LOC_PLATE_LEFT, nX - PLATE_BORDER, nY - PLATE_BORDER, GRPX_ALIGN_LEFT, 1);
    MENU_DrawLoc(IMAGE, LOC_PLATE_RIGHT,
                 nX - PLATE_BORDER + g_nSaveSlot_GrowWidth - (g_bSaveSlot_DrawOk ? 0x3f : 0x27),
                 nY - PLATE_BORDER, GRPX_ALIGN_LEFT, 1);
}

/* 0x204ba8 size 332 */
static void SaveSlot_DrawSlotButtonDel(ControlObject *pControl)
{
    const SAVESLOT *pSlot = SAVE_GetSaveSlot((unsigned)SaveSlot_GetSlotOfDelete(pControl));
    const UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    const int x = (int)(rect.nX + rect.nW / 2);
    const int y = (int)(rect.nY + rect.nH / 2);

    if (pSlot == NULL || pSlot->nState != SAVESLOT_USED)
        return;
    MENU_DrawLoc(IMAGE, LOC_DELETE, x, y, GRPX_ALIGN_CENTER, 1);
    if (MENU_IsPressed(pControl))
        MENU_DrawLoc(IMAGE, LOC_DELETE_ON, x, y, GRPX_ALIGN_CENTER, 2);
}

/* 0x20496c size 300 */
static void SaveSlot_ScrollDraw(ControlObject *pControl, int64_t nPosition)
{
    const UIRECT view = ControlObject_GetAbsoluteRect(pControl);
    const int64_t nEnd = view.nY + view.nH;
    int i;

    (void)nPosition;
    GRPX_SetClip(0, (int)view.nY, SGL_GetScreenWidth(), (int)view.nH);
    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        UIRECT rect = ControlObject_GetAbsoluteRect(s_apSlot[i]);

        if (rect.nY - PLATE_BORDER < nEnd && rect.nY - PLATE_BORDER + PLATE_HEIGHT > view.nY)
            ControlButton_Draw(s_apSlot[i]);
        if (!g_bSaveSlot_DrawOk)
            continue;
        rect = ControlObject_GetAbsoluteRect(s_apDelete[i]);
        if (rect.nY < nEnd && rect.nY + rect.nH > view.nY)
            ControlButton_Draw(s_apDelete[i]);
    }
}

/* ---- buttons -------------------------------------------------------------------------- */

/* 0x205a38 size 24 */
static void SaveSlot_Delete(intptr_t nSlot)
{
    SAVE_DeleteSlotFile((unsigned)nSlot);
    SAVE_DestroySaveSlot();
    SAVE_CreateSaveSlot();
}

/* 0x205a50 size 72 */
static void SaveSlot_GoToNewGame(int nSlot)
{
    SAVE_DeleteSlotFile((unsigned)nSlot);
    GAMEINFO_nActiveSlot = (uint8_t)nSlot;
    GAMESTATE_bNewGame = 1;
    /* PORT: GAME_Initialize empties the character pool; in the original the slots
     * keep pointers into it and free them again later */
    SAVE_DestroySaveSlot();
    GAME_ExitSaveSlotSelectCharacter();
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_SELECT_CHARACTER);
}

/* 0x204934 size 56 */
static int64_t SaveSlot_ButtonBackExe(ControlObject *pControl)
{
    (void)pControl;
    UIMainMenu_bDrawFull = 1;
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_POP, 0);
    STATE_ShowModuleMainMenu();
    SOUNDPLAY_MainMenu();
    return CONTROL_HANDLED;
}

/* 0x204a98 size 272 */
static int64_t SaveSlot_SlotButtonDelExe(ControlObject *pControl)
{
    const int nSlot = SaveSlot_GetSlotOfDelete(pControl);
    const SAVESLOT *pSlot;

    if (pControl == NULL || s_pScroll == NULL || !SaveSlot_IsClickable(pControl))
        return CONTROL_HANDLED;
    pSlot = SAVE_GetSaveSlot((unsigned)nSlot);
    if (pSlot != NULL && pSlot->nState != SAVESLOT_EMPTY) {
        SOUNDSYSTEM_Play(2);
        UIPopupMsg_CreateYesNoFromTextData(TEXTDATA_DELETE_SLOT, 0, UIPOPUPMSG_BANNER, SaveSlot_Delete,
                                           NULL, nSlot);
    }
    return CONTROL_HANDLED;
}

/* 0x204cf4 size 352 */
static int64_t SaveSlot_SlotButtonExe(ControlObject *pControl)
{
    const int nSlot = SaveSlot_GetSlotOfButton(pControl);
    const SAVESLOT *pSlot;

    if (pControl == NULL || s_pScroll == NULL || !SaveSlot_IsClickable(pControl))
        return CONTROL_HANDLED;
    SOUNDSYSTEM_Play(0);
    pSlot = SAVE_GetSaveSlot((unsigned)nSlot);
    if (pSlot == NULL)
        return CONTROL_HANDLED;
    tutorialsaveslot = nSlot;
    TutorialInit();
    if (pSlot->nState == SAVESLOT_EMPTY) {
        SaveSlot_GoToNewGame(nSlot);
    } else {
        UI_SetPopupProcessInfo(UIPOPUPPROCESS_CLEAR, 0);
        GAMESTATE_bNewGame = 0;
        SAVE_DestroySaveSlot(); /* PORT: as in SaveSlot_GoToNewGame */
        GAME_StartResumeGame(nSlot);
    }
    return CONTROL_HANDLED;
}

/* 0x205120 size 112 (name invented) */
static void SaveSlot_OnSelect(UI_BUTTON_NODE *pNode)
{
    if (pNode == NULL || pNode->pControl == NULL)
        return;
    ControlButton_SetState(pNode->pControl, CONTROLBUTTON_PRESSED);
    SaveSlot_ShowSlot(SaveSlot_GetSlotOfButton(pNode->pControl));
}

/* 0x205190 size 40 (name invented) */
static void SaveSlot_OnDeselect(UI_BUTTON_NODE *pNode)
{
    if (pNode != NULL && pNode->pControl != NULL)
        ControlButton_SetState(pNode->pControl, CONTROLBUTTON_NORMAL);
}

/* ---- the scene -------------------------------------------------------------------------- */

/* The plates start closed (part of Init and Resume, name invented) */
static void SaveSlot_StartGrowing(void)
{
    g_nSaveSlot_Width = IMGSYS_GetLoc(IMAGE, LOC_PLATE)->nWidth;
    g_nSaveSlot_GrowWidth = IMGSYS_GetLoc(IMAGE, LOC_PLATE_LEFT)->nWidth * 2;
    g_nSaveSlotTick = 0;
    g_bSaveSlot_DrawOk = 0;
}

/* 0x204328 size 1548 */
void Scene_Init_POPUP_SC_SAVESLOT(void)
{
    static const UI_BUTTON_NODE EmptyNode;
    int i;

    s_pRoot = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, 0, 0);
    s_pGroup = UI_CreateGroupBaseControl(s_pRoot, 0, 0, 0, 0);
    s_pBack = ControlButton_Create(s_pRoot, SaveSlot_ButtonBackExe);
    UIMainMenu_InitBackButton(s_pBack);
    s_pScroll = ControlScroll_Create(s_pGroup, CONTROLSCROLL_VERTICAL, SaveSlot_ScrollDraw);
    SaveSlot_Layout();
    ControlScroll_SetBarDrawType(s_pScroll, 0, 0);
    s_pTarget = UI_CreateGroupBaseControl(s_pScroll, 0, 0, SCROLL_WIDTH, CONTENT_HEIGHT);
    ControlScroll_SetTargetGroup(s_pScroll, s_pTarget);
    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        s_apDelete[i] = ControlButton_Create(s_pTarget, SaveSlot_SlotButtonDelExe);
        ControlObject_SetControlEventCallType(s_apDelete[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_apDelete[i], 0x266, 0x3d + i * SLOT_STEP, 0x42, 0x42);
        ControlButton_SetDrawType(s_apDelete[i], 5);
        ControlButton_SetDrawProc(s_apDelete[i], SaveSlot_DrawSlotButtonDel);
        ControlButton_SetScrollControl(s_apDelete[i], s_pScroll);
        s_aDeleteNode[i] = EmptyNode;
        s_aDeleteNode[i].pControl = s_apDelete[i];
    }
    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        s_apSlot[i] = ControlButton_Create(s_pTarget, SaveSlot_SlotButtonExe);
        ControlObject_SetControlEventCallType(s_apSlot[i], CONTROL_CALL_ON_RELEASE);
        ControlObject_SetRect(s_apSlot[i], SLOT_X, PLATE_BORDER + i * SLOT_STEP, SLOT_WIDTH, SLOT_HEIGHT);
        ControlButton_SetDrawType(s_apSlot[i], 5);
        ControlButton_SetDrawProc(s_apSlot[i], SaveSlot_DrawSlotButton);
        ControlButton_SetScrollControl(s_apSlot[i], s_pScroll);
        s_aSlotNode[i] = EmptyNode;
        s_aSlotNode[i].pControl = s_apSlot[i];
    }
    GAME_Initialize();
    SAVE_CreateSaveSlot();
    IMGSYS_UnitLoad(IMAGE);
    SaveSlot_StartGrowing();
    g_bSaveSlot_SlotInfo = 0;

    s_Graph.pCurrent = &s_aSlotNode[0];
    s_Graph.fpOnSelect = SaveSlot_OnSelect;
    s_Graph.fpOnDeselect = SaveSlot_OnDeselect;
    for (i = 0; i < SAVE_SLOT_COUNT; i++)
        UI_BUTTON_NODE_LinkNodeUpDown(&s_aSlotNode[i], &s_aSlotNode[(i + 1) % SAVE_SLOT_COUNT]);
    if (KEY_usingInputCategory == 0)
        s_Graph.fpOnSelect(s_Graph.pCurrent);
}

/* 0x205870 size 140 */
static void Scene_Draw_POPUP_SC_SAVESLOT(void)
{
    CONTROLSCROLL *pData;

    GRPX_Start();
    GAMELOADER_DrawBackGround(0, 0);
    ControlButton_Draw(s_pBack);
    if (s_pScroll != NULL) {
        pData = ControlObject_GetData(s_pScroll);
        pData->bBar = g_bSaveSlot_DrawOk && pData->nViewSize < CONTENT_HEIGHT;
        ControlScroll_Draw(s_pScroll);
    }
    if (UIPopupMsg_bOn)
        UIPopupMsg_Draw();
    GRPX_End();
}

/* 0x2051b8 size 984 */
void Scene_Process_POPUP_SC_SAVESLOT(void)
{
    const int nWidth = SGL_GetScreenWidth();
    const int nHeight = SGL_GetScreenHeight();

    if (s_pScroll != NULL) {
        if (nHeight > 0 && nHeight <= nWidth && (s_nScreenW != nWidth || s_nScreenH != nHeight)) {
            SaveSlot_Layout();
            SaveSlot_SetScrollPos(((const CONTROLSCROLL *)ControlObject_GetData(s_pScroll))->nPos);
            if (KEY_usingInputCategory == 0)
                SaveSlot_ShowSelected();
        }
        ControlScroll_Process(s_pScroll);
    }
    if (!g_bSaveSlot_DrawOk) {
        g_nSaveSlotTick++;
        g_nSaveSlot_GrowWidth += (g_nSaveSlotTick * g_nSaveSlotTick * 9 >> 1) + 1;
        if (g_nSaveSlot_GrowWidth > g_nSaveSlot_Width) {
            g_nSaveSlot_GrowWidth = g_nSaveSlot_Width;
            g_bSaveSlot_DrawOk = 1;
            if (!g_bSaveSlot_SlotInfo && !SAVE_IsExist()) {
                g_bSaveSlot_SlotInfo = 1;
                UIPopupMsg_CreateOKFromTextData(TEXTDATA_SLOT_INFO, UIPOPUPMSG_BANNER, NULL, 0);
            }
            HttpConnectPage(HTTP_PAGE_SLOT, NULL);
        }
    }
    Scene_Draw_POPUP_SC_SAVESLOT();
}

/* 0x205590 size 76 */
void Scene_Terminate_POPUP_SC_SAVESLOT(void)
{
    TouchHandle_DeleteControl(s_pRoot);
    s_pScroll = NULL;
    s_pTarget = NULL;
    s_nScreenW = 0;
    s_nScreenH = 0;
    SAVE_DestroySaveSlot();
    IMGSYS_UnitUnload(IMAGE);
}

/* 0x2055dc size 108 */
void Scene_Resume_POPUP_SC_SAVESLOT(void)
{
    SaveSlot_StartGrowing();
    SAVE_CreateSaveSlot();
}

/* 0x2058fc size 316 */
static void SaveSlot_PressKey(int64_t nCode)
{
    int nSlot;

    if (!KEY_bPressed)
        return;
    if (KEYSET_HasCodeImpl(nCode, KEYSET_UP)) {
        UI_BUTTON_GRAPH_MoveUp(&s_Graph);
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_DOWN)) {
        UI_BUTTON_GRAPH_MoveDown(&s_Graph);
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_LEFT)) {
        UI_BUTTON_GRAPH_MoveLeft(&s_Graph);
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_RIGHT)) {
        UI_BUTTON_GRAPH_MoveRight(&s_Graph);
    } else if (KEYSET_HasCodeImpl(nCode, KEYSET_OK)) {
        SaveSlot_ShowSelected();
        UI_BUTTON_GRAPH_PressSelectedObject(&s_Graph);
    } else if (KEYSET_HasCodeImpl(nCode, 10)) {
        nSlot = SaveSlot_GetSlotOfButton(s_Graph.pCurrent->pControl);
        if (nSlot >= 0) {
            SaveSlot_ShowSlot(nSlot);
            UI_BUTTON_NODE_PressNode(&s_aDeleteNode[nSlot]);
        }
    }
    KEY_bPressed = 0;
}

/* 0x2057c0 size 176 */
static void SaveSlot_ReleaseKey(int64_t nCode)
{
    int nSlot;

    if (KEY_bReleased && KEYSET_HasCodeImpl(nCode, KEYSET_OK)) {
        UI_BUTTON_GRAPH_ReleaseSelectedObject(&s_Graph);
        KEY_ResetReleased();
    } else if (KEYSET_HasCodeImpl(nCode, 10)) {
        nSlot = SaveSlot_GetSlotOfButton(s_Graph.pCurrent->pControl);
        if (nSlot >= 0)
            UI_BUTTON_NODE_ReleaseNode(&s_aDeleteNode[nSlot]);
    }
}

/* 0x205738 size 136 */
static void Scene_KeyPress_POPUP_SC_SAVESLOT(void)
{
    if (KEY_bPressed && KEYSET_HasCodeImpl(KEY_nCode, KEYSET_BACK)) {
        SaveSlot_ButtonBackExe(NULL);
        KEY_bPressed = 0;
    }
    if (g_bSaveSlot_DrawOk)
        SaveSlot_PressKey(KEY_nCode);
}

/* 0x205648 size 240 */
int64_t Scene_Event_POPUP_SC_SAVESLOT(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    (void)nParam2;
    if (nType >= CONTROL_INPUT_PRESS && nType <= CONTROL_INPUT_MOVE) {
        if (g_bSaveSlot_DrawOk)
            TouchHandle_Event(s_pRoot, nType, (const void *)nParam, NULL);
    } else if (nType == CONTROL_INPUT_KEYRELEASE) {
        if (g_bSaveSlot_DrawOk)
            SaveSlot_ReleaseKey(nParam);
    } else if (nType == CONTROL_INPUT_KEYPRESS) {
        Scene_KeyPress_POPUP_SC_SAVESLOT();
    }
    return 1;
}
