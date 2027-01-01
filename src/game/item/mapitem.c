/* mapitem.c - items lying on the map (MAPITEM, MAPITEMSYSTEM), the list of names
 * beside the player, the texts that rise from picked up items and the animation of
 * items falling out of a box. */
#include <string.h>

#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/draw/effect.h"
#include "game/draw/map_draw.h"
#include "game/draw/snasys_draw.h"
#include "game/event/trial.h"
#include "game/item/item.h"
#include "game/item/item_extern.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/state/clet.h"
#include "game/sys/color.h"
#include "game/ui/textctrl.h"
#include "game/ui/uiporting.h"

#define MAPITEM_WALKED_ON 2 /* MAPITEM.nFlags */

#define MSG_RANGE      12 /* pixels around the player */
#define MSG_TIME       20
#define MSG_WIDTH_MAX  222
#define PICKUPMSG_TIME 40
#define SNA_DROP       7
#define DROP_SPRITE    0x19a

MAPITEM         *MAPITEMSYSTEM_pPool;
int8_t           MAPITEMSYSTEM_nCount;
MAPITEMMSG       MAPITEMSYSTEM_Msg;      /* 0x2ff988 */
uint8_t          MAPITEMSYSTEM_bCheck;
MAPITEMPICKUPMSG MAPITEM_PICKUPMSG_Pool[MAPITEM_PICKUPMSG_MAX]; /* 0x2ffc50 */
LINKEDLIST       MAPITEM_PICKUPMSG_lnk;
int              MAPITEMPICKUPMSG_nCount;
MAPITEMDROP      MAPITEM_DROP_Pool[MAPITEM_DROP_MAX]; /* 0x300b88 */
LINKEDLIST       MAPITEMDROP_lnk;

/* The PICKUPMSG_LIST texts (names invented) */
static int s_nListY;    /* 0x300b78 */
static int s_nListNext; /* 0x300b80 offset of the next line */
static int s_nListSize; /* 0x300b84 */

/* ---- MAPITEM --------------------------------------------------------------------- */
/* 0x1c8c14 size 20 */
void MAPITEM_Initialize(MAPITEM *pMapItem)
{
    if (pMapItem != NULL) {
        pMapItem->pItem = NULL;
        pMapItem->nTime = 0;
        pMapItem->nFlags = 0;
    }
}

/* 0x1c8c28 size 56 */
void MAPITEM_Destroy(MAPITEM *pMapItem)
{
    if (pMapItem != NULL) {
        if (pMapItem->pItem != NULL)
            ITEMPOOL_Free(pMapItem->pItem);
        MAPITEM_Initialize(pMapItem);
    }
}

/* 0x1c8c60 size 44 */
void MAPITEM_Copy(const MAPITEM *pSrc, MAPITEM *pDst)
{
    if (pSrc != NULL && pDst != NULL)
        *pDst = *pSrc;
}

/* 0x1c8cf0 size 8 */
void MAPITEMMSG_Initialize(MAPITEMMSG *pMsg)
{
    pMsg->nCount = 0;
}

/* ---- the pool: slots 0 to MAPITEMSYSTEM_nCount - 1 are in use ------------------------ */
/* 0x1c8c8c size 100 */
void MAPITEMSYSTEM_Initialize(void)
{
    int i;

    MAPITEMSYSTEM_nCount = 0;
    for (i = 0; i < MAPITEMSYSTEM_POOL_SIZE && MAPITEMSYSTEM_pPool != NULL; i++)
        MAPITEM_Initialize(&MAPITEMSYSTEM_pPool[i]);
    MAPITEMMSG_Initialize(&MAPITEMSYSTEM_Msg);
    MAPITEMSYSTEM_bCheck = 0;
}

/* 0x1c8cf8 size 152 */
void MAPITEMSYSTEM_Create(void)
{
    MAPITEMSYSTEM_nCount = 0;
    MAPITEMSYSTEM_pPool = (MAPITEM *)MEM_Malloc(MAPITEMSYSTEM_POOL_SIZE * sizeof(MAPITEM));
    if (MAPITEMSYSTEM_pPool == NULL)
        return;
    MAPITEMSYSTEM_Initialize();
    MAPITEMPICKUPMSG_Create();
    MAPITEMDROP_Create();
}

/* 0x1c8d90 size 248 */
void MAPITEMSYSTEM_Destroy(void)
{
    if (MAPITEMSYSTEM_pPool != NULL) {
        MAPITEMSYSTEM_Unload();
        MEM_Free(MAPITEMSYSTEM_pPool);
        MAPITEMSYSTEM_pPool = NULL;
    }
    MAPITEMSYSTEM_nCount = 0;
    MAPITEMMSG_Initialize(&MAPITEMSYSTEM_Msg);
    MAPITEMSYSTEM_bCheck = 0;
    MAPITEMPICKUPMSG_Destroy();
    MAPITEMDROP_Destroy();
}

/* 0x1c8e88 size 140: Frees the items, for the change to another map */
void MAPITEMSYSTEM_Unload(void)
{
    int i;

    for (i = 0; i < MAPITEMSYSTEM_POOL_SIZE && MAPITEMSYSTEM_pPool != NULL; i++)
        MAPITEM_Destroy(&MAPITEMSYSTEM_pPool[i]);
    MAPITEMSYSTEM_nCount = 0;
    MAPITEMMSG_Initialize(&MAPITEMSYSTEM_Msg);
    MAPITEMSYSTEM_bCheck = 0;
}

/* 0x1c8f14 size 84 */
int MAPITEMSYSTEM_GetOldestSlot(void)
{
    int nOldest = 0;
    int i;

    if (MAPITEMSYSTEM_nCount < 1)
        return -1;
    for (i = 1; i < MAPITEMSYSTEM_nCount; i++) {
        if (MAPITEMSYSTEM_pPool[i].nTime < MAPITEMSYSTEM_pPool[nOldest].nTime)
            nOldest = i;
    }
    return nOldest;
}

/* 0x1c8f68 size 116 */
int MAPITEMSYSTEM_AllocateSlot(void)
{
    if (MAPITEMSYSTEM_nCount >= MAPITEMSYSTEM_POOL_SIZE)
        MAPITEMSYSTEM_DestroySlot(MAPITEMSYSTEM_GetOldestSlot());
    return MAPITEMSYSTEM_nCount;
}

/* 0x1c8fdc size 300 */
int MAPITEMSYSTEM_DestroySlot(int nSlot)
{
    if (nSlot < 0 || nSlot >= MAPITEMSYSTEM_nCount)
        return 0;
    if (MAPITEMSYSTEM_pPool != NULL)
        MAPITEM_Destroy(&MAPITEMSYSTEM_pPool[nSlot]);
    return MAPITEMSYSTEM_RemoveSlot(nSlot);
}

/* 0x1c9108 size 68 */
void MAPITEMSYSTEM_CopySlot(int nSrc, int nDst)
{
    if (MAPITEMSYSTEM_pPool != NULL)
        MAPITEM_Copy(&MAPITEMSYSTEM_pPool[nSrc], &MAPITEMSYSTEM_pPool[nDst]);
}

/* 0x1c914c size 180: The last slot moves into the gap. */
int MAPITEMSYSTEM_RemoveSlot(int nSlot)
{
    if (nSlot < 0 || nSlot >= MAPITEMSYSTEM_nCount)
        return 0;
    if (MAPITEMSYSTEM_nCount > 1)
        MAPITEMSYSTEM_CopySlot(MAPITEMSYSTEM_nCount - 1, nSlot);
    if (MAPITEMSYSTEM_pPool != NULL)
        MAPITEM_Initialize(&MAPITEMSYSTEM_pPool[MAPITEMSYSTEM_nCount - 1]);
    MAPITEMSYSTEM_nCount--;
    return 1;
}

/* 0x1c9200 size 12: pItem hops from (x, y); pCallback is called where it lands. */
void MAPITEMSYSTEM_DropItem(void *pItem, int16_t x, int16_t y, void (*pCallback)(void *, int, int))
{
    EFFECTSYSTEM_AddDropItem(pItem, x, y, pCallback);
}

/* 0x1c920c size 248 */
int MAPITEMSYSTEM_Add(ITEM *pItem, int x, int y)
{
    MAPITEM *pMapItem;
    int      nSlot;

    if (pItem == NULL || MAPITEMSYSTEM_pPool == NULL) /* PORT: no check of the pool in the original */
        return 0;
    nSlot = MAPITEMSYSTEM_AllocateSlot();
    if (nSlot < 0)
        return 0;
    pMapItem = &MAPITEMSYSTEM_pPool[nSlot];
    MAPITEMSYSTEM_nCount++;
    pMapItem->pItem = pItem;
    pMapItem->nX = (int16_t)x;
    pMapItem->nY = (int16_t)y;
    pMapItem->nTime = (uint64_t)g_nGlobalCoolTimeCount;
    pMapItem->nFlags &= (uint8_t)~MAPITEM_WALKED_ON;
    MAPITEMSYSTEM_bCheck = 0;
    return 1;
}

/* 0x1c9304 size 540 */
void MAPITEMSYSTEM_CreateItem(int nItemID, int nCount, int x, int y)
{
    int i;

    if (nCount < 1)
        return;
    if (ITEMDATABASE_IsStack(nItemID)) {
        ITEM *pItem = ITEMSYSTEM_CreateItem(nItemID);

        if (pItem != NULL) {
            ITEM_SetCount(pItem, nCount);
            MAPITEMSYSTEM_Add(pItem, x, y);
        }
        return;
    }
    for (i = 0; i < nCount; i++)
        MAPITEMSYSTEM_Add(ITEMSYSTEM_CreateItem(nItemID), x, y);
}

/* 0x1c9520 size 308 */
void MAPITEMSYSTEM_Draw(void)
{
    int i;

    for (i = 0; i < MAPITEMSYSTEM_nCount; i++) {
        const MAPITEM *pMapItem = &MAPITEMSYSTEM_pPool[i];
        int x = MAP_SCREEN_X(pMapItem->nX);
        int y = MAP_SCREEN_Y(pMapItem->nY);

        if (x > -8 && x < GRP_nDisplayW + 8 && y > -8 && y < GRP_nDisplayH + 8)
            ITEM_DrawDropped(pMapItem->pItem, x, y);
    }
}

/* 0x1c9654 size 312 */
void MAPITEMSYSTEM_RemoveItem(int nItemID)
{
    int nSlot = 0;

    while (nSlot < MAPITEMSYSTEM_nCount) {
        ITEM *pItem = MAPITEMSYSTEM_pPool[nSlot].pItem;

        /* PORT: a slot without item makes the original loop forever */
        if (pItem != NULL && ITEM_GetID(pItem) == nItemID) {
            MAPITEMSYSTEM_RemoveSlot(nSlot);
            ITEMPOOL_Free(pItem);
        } else {
            nSlot++;
        }
    }
}

/* 0x1c978c size 8 */
int MAPITEMSYSTEM_FindDeadMercenary(void)
{
    return -1;
}

/* 0x1c9794 size 4 */
void MAPITEMSYSTEM_RemoveDeadMercenary(void)
{
}

/* 0x1c9798 size 8 */
int MAPITEMSYSTEM_AddDeadMercenary(void)
{
    return 0;
}

/* ---- the names of the items around the player ------------------------------------------ */
static void CopyItemName(char *szOut, const ITEM *pItem, int bBroken)
{
    const char *szName = ITEMSYSTEM_GetSimpleNameEx(ITEM_GetID(pItem), bBroken);

    strncpy(szOut, szName != NULL ? szName : "", MAPITEMMSG_NAMESIZE - 1);
    szOut[MAPITEMMSG_NAMESIZE - 1] = '\0';
}

/* Cuts a name that is too wide and puts "..." behind it (inline in the original).
 * Returns its width. */
static int FitName(char *szName)
{
    int nWidth = GRPX_GetTextWidthWithFont(szName, (int)strlen(szName), 0);
    int nLength = 0;

    if (nWidth <= MSG_WIDTH_MAX)
        return nWidth;
    nWidth = 0;
    while (nWidth <= MSG_WIDTH_MAX - 6 && szName[nLength] != '\0') {
        int nNext = nLength + X_TEXTCTRL_GetCharByte((unsigned char)szName[nLength]);

        if (nNext > MAPITEMMSG_NAMESIZE - 4) /* PORT: "..." goes into the next name otherwise */
            break;
        nLength = nNext;
        nWidth = GRPX_GetTextWidthWithFont(szName, nLength, 0);
    }
    memcpy(szName + nLength, "...", 4);
    return MSG_WIDTH_MAX;
}

/* 0x1c97a0 size 940 */
void MAPITEMSYSTEM_MakeMsg(int x, int y)
{
    MAPITEMMSG  sOld;
    MAPITEMMSG *pMsg = &MAPITEMSYSTEM_Msg;
    int         nCount = 0, nWidth = 0;
    int         i, j;

    if (MAPITEMSYSTEM_nCount == 0)
        return;
    sOld = *pMsg;
    for (i = 0; i < MAPITEMSYSTEM_nCount && nCount < MAPITEMMSG_MAX; i++) {
        const MAPITEM *pMapItem = &MAPITEMSYSTEM_pPool[i];
        ITEM          *pItem = pMapItem->pItem;
        int            nNameWidth;

        if (pMapItem->nX < x - MSG_RANGE || pMapItem->nX > x + MSG_RANGE ||
            pMapItem->nY < y - MSG_RANGE || pMapItem->nY > y + MSG_RANGE)
            continue;
        if (pItem == NULL || ITEM_GetID(pItem) == ITEM_MONEY)
            continue;
        /* one that was about to go does not come back */
        for (j = 0; j < sOld.nCount && !(sOld.apItem[j] == pItem && sOld.anTime[j] < 4); j++)
            ;
        pMsg->apItem[nCount] = pItem;
        pMsg->anTime[nCount] = j < sOld.nCount ? sOld.anTime[j] : MSG_TIME;
        CopyItemName(pMsg->aszName[nCount], pItem, ITEM_IsRealBroken(pItem));
        nNameWidth = FitName(pMsg->aszName[nCount]);
        if (nNameWidth > nWidth)
            nWidth = nNameWidth;
        nCount++;
    }
    pMsg->nCount = (uint8_t)nCount;
    pMsg->nWidth = (uint8_t)nWidth;
    pMsg->nX = (int16_t)x;
    pMsg->nY = (int16_t)y;
}

/* 0x1c9b4c size 356 */
void MAPITEMSYSTEM_ProcessMsg(void)
{
    int i;

    for (i = 0; i < MAPITEMSYSTEM_Msg.nCount; i++) {
        if (MAPITEMSYSTEM_Msg.anTime[i] != 0)
            MAPITEMSYSTEM_Msg.anTime[i]--;
    }
}

/* 0x1c9cb0 size 616 */
void MAPITEMSYSTEM_DrawMsg(void)
{
    const MAPITEMMSG *pMsg = &MAPITEMSYSTEM_Msg;
    int nLines = 0;
    int nLineHeight, nHeight, x, y, i;

    for (i = 0; i < pMsg->nCount; i++)
        nLines += pMsg->anTime[i] != 0;
    if (nLines == 0)
        return;
    x = MAP_SCREEN_X(pMsg->nX);
    y = MAP_SCREEN_Y(pMsg->nY);
    Point_ChangeGameBufferPosToUIBufferPos(&x, &y);
    x -= 12;
    y += 22;
    nLineHeight = (int)GRPX_GetFontHeight(0) + 2;
    nHeight = nLineHeight * nLines;
    if (nHeight < 30)
        nHeight = 29;
    UIPorting_DrawBalloonRectEx(x, y, pMsg->nWidth, nHeight + 6);
    y += 6;
    for (i = 0; i < pMsg->nCount; i++) {
        int nColor;

        if (pMsg->anTime[i] == 0)
            continue;
        nColor = ITEMSYSTEM_GetColorAsGrade(pMsg->apItem[i]);
        if (nColor == COLOR_nValue[0])
            nColor = COLOR_nValue[1];
        GRPX_SetFontColor(GRPX_GetColorFromGRP((unsigned)nColor));
        GRPX_DrawStringWithFont(pMsg->aszName[i], x, y, 0, 0);
        y += nLineHeight;
    }
}

/* ---- pick-up texts ------------------------------------------------------------------------ */
/* PORT: the gold of texts that are cut short, as when the map changes. The original
 * forgets it, and each time one of the 300 ITEMs is lost until the game is loaded
 * again; in the end monsters drop nothing any more, not even what a quest wants. */
static void FreeGold(void)
{
    int i;

    for (i = 0; i < MAPITEM_PICKUPMSG_MAX; i++) {
        MAPITEMPICKUPMSG *pMsg = &MAPITEM_PICKUPMSG_Pool[i];

        if (pMsg->nTime > 0 && pMsg->pItem != NULL && pMsg->bMoney && ITEMPOOL_pPool != NULL &&
            ITEM_GetID(pMsg->pItem) == ITEM_MONEY)
            ITEMPOOL_Free(pMsg->pItem);
        pMsg->bMoney = 0;
    }
}

/* 0x1c9f18 size 324 */
void MAPITEMPICKUPMSG_Create(void)
{
    int i;

    FreeGold();
    for (i = 0; i < MAPITEM_PICKUPMSG_MAX; i++)
        MAPITEMPICKUPMSG_Initialize(&MAPITEM_PICKUPMSG_Pool[i]);
    MAPITEMPICKUPMSG_Destroy();
}

/* 0x1ca05c size 20 */
void MAPITEMPICKUPMSG_Initialize(void *pMsg)
{
    MAPITEMPICKUPMSG *p = (MAPITEMPICKUPMSG *)pMsg;

    if (p != NULL) {
        p->pItem = NULL;
        p->nTime = -1;
    }
}

/* 0x1ca070 size 56 */
void MAPITEMPICKUPMSG_Destroy(void)
{
    FreeGold();
    LINKEDLIST_reset(&MAPITEM_PICKUPMSG_lnk, NULL, MAPITEMPICKUPMSG_Initialize);
    LINKEDLIST_clear(&MAPITEM_PICKUPMSG_lnk);
}

/* 0x1ca0a8 size 64 */
MAPITEMPICKUPMSG *MAPITEMPICKUPMSG_Allocate(void)
{
    int i;

    for (i = 0; i < MAPITEM_PICKUPMSG_MAX; i++) {
        if (MAPITEM_PICKUPMSG_Pool[i].nTime < 0 && MAPITEM_PICKUPMSG_Pool[i].pItem == NULL)
            return &MAPITEM_PICKUPMSG_Pool[i];
    }
    return NULL;
}

/* 0x1ca0e8 size 148 */
int MAPITEMPICKUPMSG_Process(MAPITEMPICKUPMSG *pMsg)
{
    if (pMsg->nTime > 0) {
        if (--pMsg->nTime == 0) {
            /* Gold was only counted, so the ITEM is still ours. PORT: the original asks
             * pItem itself. A potion that joined a stack was freed when it was picked up; if a
             * monster had dropped gold in the same ITEM since then, that was freed while it
             * lay on the ground, and later two things shared one ITEM. */
            if (pMsg->bMoney)
                ITEMPOOL_Free(pMsg->pItem);
            LINKEDLIST_remove(&pMsg->sLink);
            MAPITEMPICKUPMSG_DecCount();
            return 0;
        }
        if (pMsg->nTime < 16)
            pMsg->nOffset--;
    }
    return 1;
}

/* 0x1ca17c size 568 */
int64_t MAPITEMPICKUPMSG_Draw(void *pMsg, void *pUnused)
{
    const MAPITEMPICKUPMSG *p = (const MAPITEMPICKUPMSG *)pMsg;
    int nFaceX, nFaceY, x, y;

    (void)pUnused;
    if (p->nTime < 1)
        return 1;
    y = MAP_SCREEN_Y(p->nY);
    CHAR_GetFaceOffset(p->pChar, &nFaceX, &nFaceY);
    if (p->nAlign == 2) {
        x = p->nLeft;
    } else {
        x = MAP_SCREEN_X(p->pChar->nX);
        if (p->nAlign == 1 && x > GRP_nScreenWidth - 100)
            x += nFaceX - 99;
        else
            x += 20 - nFaceX;
    }
    if (p->nType == PICKUPMSG_LIST)
        y = s_nListY + p->nOffset;
    else if (p->nType == PICKUPMSG_ON_CHAR)
        y = MAP_SCREEN_Y(p->pChar->nY) - nFaceY + p->nOffset;
    Point_ChangeGameBufferPosToUIBufferPos(&x, &y);
    if (p->bMoney) {
        MONEY_DrawPorting(p->pItem->nValue, x, y + 2, 0, 1, 0, 0, COLOR_nValue[0]);
    } else {
        GRPX_SetFontColor(GRPX_GetColorFromGRP((unsigned)ITEMSYSTEM_GetColorAsGrade(p->pItem)));
        GRPX_DrawStringWithFont(p->szName, x, y, 0, 0);
    }
    return 1;
}

/* 0x1ca3b4 size 24 */
void MAPITEMPICKUPMSG_IncCount(void)
{
    MAPITEMPICKUPMSG_nCount++;
}

/* 0x1ca3cc size 32 */
void MAPITEMPICKUPMSG_DecCount(void)
{
    if (MAPITEMPICKUPMSG_nCount > 0)
        MAPITEMPICKUPMSG_nCount--;
    else
        MAPITEMPICKUPMSG_nCount = 0;
}

/* 0x1ca3ec size 16 */
int MAPITEMPICKUPMSG_GetCount(void)
{
    return MAPITEMPICKUPMSG_nCount;
}

/* 0x1ca3fc size 16 */
void MAPITEMPICKUPMSG_ResetCount(void)
{
    MAPITEMPICKUPMSG_nCount = 0;
}

/* 0x1ca40c size 28 */
MAPITEMPICKUPMSG *MAPITEMSYSTEM_GetPickupMsgHead(void)
{
    LINKEDLISTITEM *pLink = LINKEDLIST_getHead(&MAPITEM_PICKUPMSG_lnk);

    return pLink != NULL ? (MAPITEMPICKUPMSG *)LINKEDLISTITEM_getData(pLink) : NULL;
}

/* 0x1ca428 size 28 */
MAPITEMPICKUPMSG *MAPITEMSYSTEM_GetPickupMsgTail(void)
{
    LINKEDLISTITEM *pLink = LINKEDLIST_getTail(&MAPITEM_PICKUPMSG_lnk);

    return pLink != NULL ? (MAPITEMPICKUPMSG *)LINKEDLISTITEM_getData(pLink) : NULL;
}

/* 0x1ca444 size 4 */
void MAPITEMSYSTEM_CreatePickupMsg(void)
{
    MAPITEMPICKUPMSG_Create();
}

/* 0x1ca448 size 56 */
void MAPITEMSYSTEM_DestroyPickupMsg(void)
{
    MAPITEMPICKUPMSG_Destroy();
}

/* 0x1ca480 size 444 */
void MAPITEMSYSTEM_AddPickupMsg(CHAR *pChar, int x, int y, int nLeft, int nOffset, ITEM *pItem,
                                int nAlign, int nType)
{
    MAPITEMPICKUPMSG *pMsg;

    if (pItem == NULL)
        return;
    pMsg = MAPITEMPICKUPMSG_Allocate();
    if (pMsg == NULL) {
        if (ITEM_GetID(pItem) == ITEM_MONEY) /* PORT: lost in the original */
            ITEMPOOL_Free(pItem);
        return;
    }
    pMsg->pItem = pItem;
    pMsg->bMoney = ITEM_GetID(pItem) == ITEM_MONEY;
    pMsg->nLeft = (int16_t)nLeft;
    if (nType == PICKUPMSG_LIST) {
        int nSize = (int)LINKEDLIST_size(&MAPITEM_PICKUPMSG_lnk);

        pMsg->nOffset = (int16_t)s_nListNext;
        s_nListNext += nOffset;
        if (nSize > s_nListSize)
            s_nListSize = nSize;
        if (s_nListSize > 4) /* the list moves up */
            s_nListY -= nOffset;
    } else if (nType == PICKUPMSG_ON_CHAR) {
        pMsg->nOffset = (int16_t)nOffset;
    }
    CopyItemName(pMsg->szName, pItem, 0);
    pMsg->nX = (int16_t)x;
    pMsg->nY = (int16_t)y;
    pMsg->nTime = PICKUPMSG_TIME;
    pMsg->pChar = pChar;
    pMsg->nAlign = (uint8_t)nAlign;
    pMsg->nType = (uint8_t)nType;
    LINKEDLIST_insertTail(&MAPITEM_PICKUPMSG_lnk, &pMsg->sLink, pMsg);
}

/* 0x1ca63c size 24 */
void MAPITEMSYSTEM_DrawPickupMsg(void)
{
    LINKEDLIST_navigation(&MAPITEM_PICKUPMSG_lnk, MAPITEMPICKUPMSG_Draw, NULL);
}

/* 0x1ca654 size 200: When a text ends, the ones behind it wait for the next frame: its link is
 * already cleared. The same in MAPITEMSYSTEM_ProcessDrop. */
void MAPITEMSYSTEM_ProcessPickupMsg(void)
{
    LINKEDLISTITEM *pLink;

    for (pLink = LINKEDLIST_getHead(&MAPITEM_PICKUPMSG_lnk); pLink != NULL; pLink = pLink->pNext) {
        MAPITEMPICKUPMSG *pMsg = (MAPITEMPICKUPMSG *)LINKEDLISTITEM_getData(pLink);

        if (pMsg != NULL)
            MAPITEMPICKUPMSG_Process(pMsg);
    }
}

/* 0x1ca71c size 80 */
int MAPITEMSYSTEM_IsPickupMsgOn(void)
{
    if (LINKEDLIST_getHead(&MAPITEM_PICKUPMSG_lnk) != NULL)
        return 1;
    s_nListSize = 0;
    s_nListNext = 0;
    s_nListY = GRP_nScreenHeight - 116;
    return 0;
}

/* ---- items falling out of a box -------------------------------------------------------------- */
/* 0x1ca76c size 324 */
void MAPITEMDROP_Create(void)
{
    int i;

    for (i = 0; i < MAPITEM_DROP_MAX; i++)
        MAPITEMDROP_Initialize(&MAPITEM_DROP_Pool[i]);
    MAPITEMDROP_Destroy();
}

/* 0x1ca8b0 size 20 */
void MAPITEMDROP_Initialize(void *pDrop)
{
    MAPITEMDROP *p = (MAPITEMDROP *)pDrop;

    if (p != NULL) {
        p->pItem = NULL;
        p->nTime = -1;
    }
}

/* 0x1ca8c4 size 56 */
void MAPITEMDROP_Destroy(void)
{
    LINKEDLIST_reset(&MAPITEMDROP_lnk, NULL, MAPITEMDROP_Initialize);
    LINKEDLIST_clear(&MAPITEMDROP_lnk);
}

/* 0x1ca8fc size 64 */
MAPITEMDROP *MAPITEMDROP_Allocate(void)
{
    int i;

    for (i = 0; i < MAPITEM_DROP_MAX; i++) {
        if (MAPITEM_DROP_Pool[i].nTime < 0 && MAPITEM_DROP_Pool[i].pItem == NULL)
            return &MAPITEM_DROP_Pool[i];
    }
    return NULL;
}

/* 0x1ca93c size 260 */
int MAPITEMDROP_Process(MAPITEMDROP *pDrop)
{
    if (pDrop->nTime < 1 || --pDrop->nTime != 0)
        return 1;
    MAPITEMSYSTEM_Add(pDrop->pItem, pDrop->nItemX, pDrop->nItemY);
    return 0;
}

/* 0x1caa40 size 224 */
int64_t MAPITEMDROP_Draw(void *pDrop, void *pUnused)
{
    const MAPITEMDROP *p = (const MAPITEMDROP *)pDrop;

    SPR *pOwn = TRIAL_GetDropSprite(ITEM_GetID(p->pItem)); /* PORT */

    (void)pUnused;
    if (p->nTime > 0)
        SNASYS_DrawAnimationAsSprite(SNA_DROP, p->nAnimation,
                                     SNASYS_GetFrameSize(SNA_DROP, p->nAnimation) - p->nTime - 1,
                                     MAP_SCREEN_X(p->nX), MAP_SCREEN_Y(p->nY), NULL,
                                     pOwn != NULL ? pOwn : SNASYS_GetSprite(SNA_DROP, DROP_SPRITE));
    return 1;
}

/* 0x1cab20 size 28 */
MAPITEMDROP *MAPITEMSYSTEM_GetDropHead(void)
{
    LINKEDLISTITEM *pLink = LINKEDLIST_getHead(&MAPITEMDROP_lnk);

    return pLink != NULL ? (MAPITEMDROP *)LINKEDLISTITEM_getData(pLink) : NULL;
}

/* 0x1cab3c size 28 */
MAPITEMDROP *MAPITEMSYSTEM_GetDropTail(void)
{
    LINKEDLISTITEM *pLink = LINKEDLIST_getTail(&MAPITEMDROP_lnk);

    return pLink != NULL ? (MAPITEMDROP *)LINKEDLISTITEM_getData(pLink) : NULL;
}

/* 0x1cab58 size 4 */
void MAPITEMSYSTEM_CreateDrop(void)
{
    MAPITEMDROP_Create();
}

/* 0x1cab5c size 56 */
void MAPITEMSYSTEM_DestroyDrop(void)
{
    MAPITEMDROP_Destroy();
}

/* 0x1cab94 size 144 */
void MAPITEMSYSTEM_AddDrop(void *pUnused, int x, int y, int nItemX, int nItemY, int nAnimation,
                           ITEM *pItem)
{
    MAPITEMDROP *pDrop;

    (void)pUnused;
    if (pItem == NULL)
        return;
    pDrop = MAPITEMDROP_Allocate();
    if (pDrop == NULL)
        return;
    pDrop->pItem = pItem;
    pDrop->nX = (int16_t)x;
    pDrop->nY = (int16_t)y;
    pDrop->nItemX = (int16_t)nItemX;
    pDrop->nItemY = (int16_t)nItemY;
    pDrop->nAnimation = nAnimation;
    pDrop->nTime = SNASYS_GetFrameSize(SNA_DROP, nAnimation);
    LINKEDLIST_insertTail(&MAPITEMDROP_lnk, &pDrop->sLink, pDrop);
}

/* 0x1cac24 size 24 */
void MAPITEMSYSTEM_DrawDrop(void)
{
    LINKEDLIST_navigation(&MAPITEMDROP_lnk, MAPITEMDROP_Draw, NULL);
}

/* 0x1cac3c size 308 */
void MAPITEMSYSTEM_ProcessDrop(void)
{
    LINKEDLISTITEM *pLink;

    for (pLink = LINKEDLIST_getHead(&MAPITEMDROP_lnk); pLink != NULL; pLink = pLink->pNext) {
        MAPITEMDROP *pDrop = (MAPITEMDROP *)LINKEDLISTITEM_getData(pLink);

        if (pDrop != NULL && !MAPITEMDROP_Process(pDrop))
            LINKEDLIST_remove(pLink);
    }
}

/* 0x1cad70 size 36 */
int MAPITEMSYSTEM_IsDropOn(void)
{
    return LINKEDLIST_getHead(&MAPITEMDROP_lnk) != NULL;
}
