/* shopui.c - what the screens of this directory have in common (shopui.h). The
 * addresses are those of all the copies in the original. */
#include "game/menu/menu.h"
#include "game/sgl/grp.h"
#include "game/shop/money.h"
#include "game/shop/shopui.h"
#include "game/state/clet.h"
#include "game/state/state.h"
#include "game/sys/key.h"
#include "game/ui/touch.h"

/* ---- arrow keys ------------------------------------------------------------- */

/* The group whose cursor a node moves, or NULL (inlined, name invented) */
static ControlObject *SHOPUI_GetNodeGroup(const UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent;

    if (pNode == NULL || pNode->pControl == NULL)
        return NULL;
    pParent = ControlObject_GetParent(pNode->pControl);
    if (pParent == NULL || ControlObject_GetFocusType(pNode->pControl) == 0 ||
        ControlObject_GetActive(pParent) != CONTROL_ACTIVE_ON)
        return NULL;
    return pParent;
}

/* 0x1602a0, 0x17d2ec, both size 108: UIInputItemCount_OnEnterNode, UIStore_OnEnterNode;
 * also the first part of the longer OnEnterNode functions */
void SHOPUI_OnEnterNode(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent = SHOPUI_GetNodeGroup(pNode);

    if (pParent == NULL)
        return;
    TouchHandle_SetCursor(pParent, pNode->pControl);
    ControlObject_CalcCursorIndex(pNode->pControl);
}

/* 0x16030c, 0x17d358, 0x169494, all size 96: UIInputItemCount_OnExitNode,
 * UIStore_OnExitNode, UIMix_OnExitNode; also UIMerc_OnExitMercElemNode and
 * UIHelp_OnExitNode */
void SHOPUI_OnExitNode(UI_BUTTON_NODE *pNode)
{
    ControlObject *pParent = SHOPUI_GetNodeGroup(pNode);

    if (pParent != NULL)
        TouchHandle_SetCursor(pParent, NULL);
}

/* 0x17d6a4, 0x169714, both size 108: UIStore_SetScrollPosition, UIMix_SetScrollPosition;
 * also UIMerc_... and UIHelp_SetScrollPosition */
void SHOPUI_SetScrollPosition(ControlObject *pScroll, int64_t nPos)
{
    CONTROLSCROLL *pData = pScroll == NULL ? NULL : ControlObject_GetData(pScroll);
    int64_t nMin;

    if (pData == NULL || pData->nViewSize >= pData->nContentSize)
        return;
    nMin = pData->nViewSize - pData->nContentSize;
    pData->nState = CONTROLSCROLL_IDLE;
    pData->nVelocity = 0;
    pData->nPos = nPos > pData->nMaxPos ? pData->nMaxPos : nPos < nMin ? nMin : nPos;
    if (pData->pTargetGroup != NULL)
        ControlObject_SetPoint(pData->pTargetGroup, ControlObject_GetRelativePoint(pData->pTargetGroup).nX,
                               pData->nPos);
}

/* 0x17d1e4, 0x16938c, both size 264: UIStore_AdjustScrollPosition,
 * UIMix_AdjustScrollPosition; also UIMerc_... and UIHelp_AdjustScrollPosition */
void SHOPUI_AdjustScrollPosition(ControlObject *pScroll, const ControlObject *pControl)
{
    const CONTROLSCROLL *pData = pScroll == NULL ? NULL : ControlObject_GetData(pScroll);
    UIRECT rect, view;

    if (pData == NULL || pData->nViewSize >= pData->nContentSize)
        return;
    rect = ControlObject_GetAbsoluteRect(pControl);
    view = ControlObject_GetAbsoluteRect(pScroll);
    if (rect.nY < view.nY)
        SHOPUI_SetScrollPosition(pScroll, pData->nPos + (view.nY - rect.nY) + 30);
    else if (rect.nY + rect.nH > view.nY + view.nH)
        SHOPUI_SetScrollPosition(pScroll,
                                 pData->nPos + (view.nY + view.nH) - (rect.nY + rect.nH) - 30);
}

void SHOPUI_ClickSelected(const UI_BUTTON_GRAPH *pGraph) /* inlined everywhere */
{
    UI_BUTTON_GRAPH_PressSelectedObject(pGraph);
    UI_BUTTON_GRAPH_ReleaseSelectedObject(pGraph);
}

/* ---- a count with arrows (PORT) ------------------------------------------------ */

static const ControlObject *s_pHeld; /* the arrow that is down */
static int64_t s_nHeldFrame;         /* since when */
static int     s_bHeld;              /* long enough to count by itself */

/* Ten at a time and more go over the round numbers. */
static int64_t SHOPUI_StepCount(int64_t nCount, int64_t nStep, int bUp)
{
    return bUp ? (nCount / nStep + 1) * nStep : (nCount - 1) / nStep * nStep;
}

int64_t SHOPUI_HoldCount(const ControlObject *pDown, const ControlObject *pUp, int64_t nCount, int64_t nMax)
{
    const ControlObject *pHeld = MENU_IsPressed(pDown) ? pDown : MENU_IsPressed(pUp) ? pUp : NULL;
    int64_t nFrames;

    if (pHeld == NULL || pHeld != s_pHeld) {
        s_pHeld = pHeld;
        s_nHeldFrame = g_nGlobalFrame;
        s_bHeld = 0;
        return nCount;
    }
    nFrames = g_nGlobalFrame - s_nHeldFrame; /* some 16 in a second */
    if (nFrames < 8 || nMax < 1)
        return nCount;
    s_bHeld = 1;
    nCount = SHOPUI_StepCount(nCount, nFrames < 24 ? 1 : nFrames < 40 ? 5 : nFrames < 60 ? 10 : 25, pHeld == pUp);
    return nCount < 1 ? 1 : nCount > nMax ? nMax : nCount;
}

int SHOPUI_WasHeld(void)
{
    const int bHeld = s_bHeld;

    s_bHeld = 0;
    s_pHeld = NULL;
    return bHeld;
}

/* ---- drawing ------------------------------------------------------------------ */

/* inlined in the Scene_Draw_* functions */
void SHOPUI_DrawBackground(void)
{
    if (!UI_GetRefreshLCDFlag()) {
        GRP_SetScreenSizeFull(); /* PORT */
        GRP_RestoreLCD();
        return;
    }
    STATE_fpResume();
    GRP_SetScreenSizeFull(); /* PORT */
    GRP_AddAlpha(0x41);
    GRP_nColor = 0;
    GRP_FillRect(0, 0, GRP_nDisplayW, GRP_nDisplayH);
    GRP_RemoveFilter();
    GRP_SaveLCD();
    UI_SetRefreshLCDFlag(0);
}

void SHOPUI_SetTextColor(void) /* inlined everywhere */
{
    GRPX_SetFontColorFromRGB(0xe2, 0xcb, 0x9e);
}

void SHOPUI_DrawItemCursor(const ControlObject *pItem) /* inlined everywhere */
{
    const UIRECT rect = ControlObject_GetAbsoluteRect(pItem);

    MENU_DrawLoc(IMAGE_FRAME, 0x27, (int)rect.nX - 5, (int)rect.nY - 5, GRPX_ALIGN_LEFT, 2);
}

/* ---- the inventory -------------------------------------------------------------- */

ControlObject *SHOPUI_CreateItem(ControlObject *pParent, int64_t x, int64_t y, CONTROL_CONTROLPROC fpItem)
{
    ControlObject *pItem = ControlItem_Create(pParent, x, y, fpItem);

    TouchHandle_UnuseControlEventMove(pItem);
    TouchHandle_UnuseControlEventOn(pItem);
    TouchHandle_UnuseControlEventDrop(pItem);
    return pItem;
}

void SHOPUI_CreateItemGrid(ControlObject *pGroup, UI_BUTTON_NODE *pNode, CONTROL_CONTROLPROC fpItem)
{
    int i;

    for (i = 0; i < 16; i++)
        pNode[i].pControl = SHOPUI_CreateItem(pGroup, i % 4 * 0x53, i / 4 * 0x53, fpItem);
}

/* the last part of UIStore_CreateMain and UIMix_CreateMainControl */
void INVENPANEL_Create(INVENPANEL *pPanel, ControlObject *pRoot, CONTROL_CONTROLPROC fpItem,
                       CONTROL_CONTROLPROC fpBag)
{
    int64_t y = 0;
    int i;

    pPanel->pRoot = pRoot;
    pPanel->pGroup = UI_CreateGroupBaseControl(pRoot, 0x1e4, 0, 0x18b, 0x1af);
    pPanel->pItemGroup = UI_CreateGroupBaseControl(pPanel->pGroup, 0x22, 0x1b, 0x143, 0x143);
    SHOPUI_CreateItemGrid(pPanel->pItemGroup, pPanel->aItem, fpItem);
    pPanel->pBagGroup = UI_CreateGroupBaseControl(pPanel->pGroup, 0x185, 0xc, 0x39, 0x18c);
    for (i = 0; i < INVEN_BAG_COUNT; i++) {
        ControlObject *pBag = ControlItem_Create(pPanel->pBagGroup, 0, y, fpBag);

        ControlObject_SetRect(pBag, 0, y, 0x39, 0x39);
        if (KEY_usingInputCategory != 0)
            TouchHandle_UnuseControlEventMove(pBag);
        TouchHandle_UnuseControlEventOn(pBag);
        TouchHandle_UnuseControlEventDrop(pBag);
        pPanel->aBag[i].pControl = pBag;
        y += i < 4 ? 0x45 : 0x46;
    }
}

/* the last part of UIStore_InitGraph and UIMix_InitGraph */
void INVENPANEL_LinkBags(INVENPANEL *pPanel)
{
    int i;

    for (i = 0; i < INVEN_BAG_COUNT; i++) {
        UI_BUTTON_NODE_LinkNodeUpDown(&pPanel->aBag[i], &pPanel->aBag[(i + 1) % INVEN_BAG_COUNT]);
        if (i < 4)
            UI_BUTTON_NODE_LinkNodeLeftRight(&pPanel->aItem[i * 4 + 3], &pPanel->aBag[i]);
        else
            UI_BUTTON_NODE_LinkNodeToLeft(&pPanel->aItem[15], &pPanel->aBag[i]);
    }
}

/* 0x17b884, 0x166898, both size 152: UIStore_RefreshInvenBag, UIMix_RefreshInvenBag */
void INVENPANEL_RefreshBags(INVENPANEL *pPanel)
{
    int i;

    for (i = 0; i < INVEN_BAG_COUNT; i++)
        ControlItem_SetItem(ControlObject_GetChild(pPanel->pBagGroup, (unsigned)i), INVEN_pBagSlot[i]);
}

/* 0x17bad0, 0x166ae4, both size 180: UIStore_RefreshInvenItem, UIMix_RefreshInvenItem */
void INVENPANEL_RefreshItems(INVENPANEL *pPanel)
{
    const int nSize = INVEN_GetBagSize(INVEN_nBagSlotSelected);
    int i;

    for (i = 0; i < INVEN_SLOT_COUNT; i++) {
        ControlObject *pItem = ControlObject_GetChild(pPanel->pItemGroup, (unsigned)i);

        ControlObject_SetActive(pItem, i < nSize);
        ControlObject_SetShow(pItem, i < nSize);
        /* PORT: the places a smaller bag does not have kept the items of the bag before */
        ControlItem_SetItem(pItem, i < nSize ? INVEN_pItem[INVEN_nBagSlotSelected][i] : NULL);
    }
}

/* 0x17b7c0, size 196: UIStore_GetInvenBagSlotIndex, also UIMix_GetInvenBagSlotIndex.
 * INVEN_BAG_COUNT when it is none of them */
int64_t INVENPANEL_GetBagIndex(const INVENPANEL *pPanel, const ControlObject *pControl)
{
    int i;

    for (i = 0; i < INVEN_BAG_COUNT; i++) {
        if (ControlObject_GetChild(pPanel->pBagGroup, (unsigned)i) == pControl)
            break;
    }
    return i;
}

/* 0x17b91c, size 436: UIStore_GetInvenItemSlotIndex, also UIMix_GetInvenItemSlotIndex.
 * INVEN_SLOT_COUNT when it is none of them */
int64_t INVENPANEL_GetItemIndex(const INVENPANEL *pPanel, const ControlObject *pControl)
{
    int i;

    for (i = 0; i < INVEN_SLOT_COUNT; i++) {
        if (ControlObject_GetChild(pPanel->pItemGroup, (unsigned)i) == pControl)
            break;
    }
    return i;
}

/* 0x17c478, 0x167dd0, both size 260: UIStore_DrawInvenBackground, UIMix_DrawInvenBackground */
void INVENPANEL_DrawBackground(const INVENPANEL *pPanel)
{
    UIRECT rect;
    int i;

    for (i = INVEN_BAG_COUNT - 1; i >= 0; i--) {
        rect = ControlObject_GetAbsoluteRect(ControlObject_GetChild(pPanel->pBagGroup, (unsigned)i));
        MENU_DrawLoc(IMAGE_FRAME, 0x14, (int)rect.nX - 5, (int)rect.nY - 12, GRPX_ALIGN_LEFT, 1);
    }
    rect = ControlObject_GetAbsoluteRect(pPanel->pGroup);
    UI_DrawBorderRect((int)rect.nX, (int)rect.nY, rect.nW, rect.nH);
    UI_DrawTextBackground((int)rect.nX + 0x22, (int)rect.nY + 0x170, 0x143);
    MONEY_DrawWithUnit(INVEN_GetMoney(), (int)rect.nX + 0x22, (int)rect.nY + 0x16d);
}

/* 0x17c57c size 372: UIStore_DrawInvenItemGroup; 0x167ed4 size 352: UIMix_DrawInvenItemGroup */
void INVENPANEL_DrawItems(const INVENPANEL *pPanel, int bCheckRoot)
{
    const int nSize = INVEN_GetBagSize(INVEN_nBagSlotSelected);
    int i;

    for (i = 0; i < nSize; i++) {
        ControlObject *pItem = ControlObject_GetChild(pPanel->pItemGroup, (unsigned)i);
        const UIRECT rect = ControlObject_GetAbsoluteRect(pItem);

        MENU_DrawLoc(IMAGE_FRAME, 0x29, (int)rect.nX, (int)rect.nY, GRPX_ALIGN_LEFT, 1);
        ControlItem_Draw(pItem);
    }
    if ((!bCheckRoot || ControlObject_GetCursor(pPanel->pRoot) == pPanel->pGroup) &&
        ControlObject_GetCursor(pPanel->pGroup) == pPanel->pItemGroup &&
        ControlObject_GetCursor(pPanel->pItemGroup) != NULL)
        SHOPUI_DrawItemCursor(ControlObject_GetCursor(pPanel->pItemGroup));
}

/* 0x17c6f0, 0x168034, both size 792: UIStore_DrawInvenBagGroup, UIMix_DrawInvenBagGroup */
void INVENPANEL_DrawBags(const INVENPANEL *pPanel)
{
    int i;

    for (i = 0; i < INVEN_BAG_COUNT; i++) {
        const UIRECT rect = ControlObject_GetAbsoluteRect(ControlObject_GetChild(pPanel->pBagGroup, (unsigned)i));
        const int nLoc = i == INVEN_BAG_QUEST ? 10 : 6;
        const int x = (int)rect.nX;
        const int y = (int)rect.nY;

        if (i != 0 && i != INVEN_BAG_QUEST && INVEN_GetBagSize(i) <= 0) {
            GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_FRAME), x + 5, y + 5, IMGSYS_GetLoc(IMAGE_FRAME, 9),
                          GRPX_ALIGN_LEFT, 1, 0x28);
            continue;
        }
        if (i == INVEN_nBagSlotSelected) {
            MENU_DrawLoc(IMAGE_FRAME, 0x13, x - 5, y - 12, GRPX_ALIGN_LEFT, 1);
            if (i == 0)
                MENU_DrawLoc(IMAGE_FRAME, 0x15, x - 0x13, y - 12, GRPX_ALIGN_LEFT, 1);
            else if (i == INVEN_BAG_QUEST)
                MENU_DrawLoc(IMAGE_FRAME, 0x1f, x - 0x13, y + 0x26, GRPX_ALIGN_LEFT, 1);
            MENU_DrawLoc(IMAGE_FRAME, nLoc, x + 5, y + 5, GRPX_ALIGN_LEFT, 1);
        } else {
            GRPX_DrawPart(IMGSYS_GetGroup(IMAGE_FRAME), x + 5, y + 5, IMGSYS_GetLoc(IMAGE_FRAME, nLoc),
                          GRPX_ALIGN_LEFT, 1, 0x28);
        }
        if (KEY_usingInputCategory == 0 && ControlObject_GetCursor(pPanel->pRoot) == pPanel->pGroup &&
            ControlObject_GetCursor(pPanel->pGroup) == pPanel->pBagGroup &&
            ControlObject_GetCursor(pPanel->pBagGroup) != NULL) {
            const UIRECT cursor = ControlObject_GetAbsoluteRect(ControlObject_GetCursor(pPanel->pBagGroup));

            MENU_DrawLoc(IMAGE_FRAME, 0x27, (int)cursor.nX - 12, (int)cursor.nY - 12, GRPX_ALIGN_LEFT, 2);
        }
    }
}
