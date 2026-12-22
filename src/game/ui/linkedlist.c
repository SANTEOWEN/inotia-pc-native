/* linkedlist.c - LINKEDLIST_*, LINKEDLISTITEM_*, Stack_* (see container.h). */
#include "game/ui/container.h"

#include "game/core/mem.h"
#include "game/ui/ui_extern.h"

/* 0x001400f8 size 16 */
void LINKEDLIST_reset(LINKEDLIST *pList, LINKEDLIST_FREEITEM fpFreeItem,
                      LINKEDLIST_FREEDATA fpFreeData)
{
    pList->pHead = NULL;
    pList->pTail = NULL;
    pList->nCount = 0;
    pList->fpFreeItem = fpFreeItem;
    pList->fpFreeData = fpFreeData;
}

/* 0x00140108 size 8 */
LINKEDLISTITEM *LINKEDLIST_getHead(const LINKEDLIST *pList)
{
    return pList->pHead;
}

/* 0x00140110 size 176 */
LINKEDLISTITEM *LINKEDLIST_getAndRemoveHead(LINKEDLIST *pList)
{
    LINKEDLISTITEM *pItem = pList->pHead;

    LINKEDLIST_remove(pItem);
    return pItem;
}

/* 0x001401c0 size 184 */
void LINKEDLIST_remove(LINKEDLISTITEM *pItem)
{
    LINKEDLIST *pList;

    if (pItem == NULL)
        return;
    pList = pItem->pList;
    if (pList == NULL) {
        LINKEDLISTITEM_reset(pItem);
        return;
    }
    LINKEDLIST_removeLink(pItem);
    if (pList->fpFreeData != NULL) {
        pList->fpFreeData(pItem->pData);
        pItem->pData = NULL;
    }
    if (pList->fpFreeItem != NULL)
        pList->fpFreeItem(pItem);
}

/* 0x00140278 size 8 */
LINKEDLISTITEM *LINKEDLIST_getTail(const LINKEDLIST *pList)
{
    return pList->pTail;
}

/* 0x00140280 size 176 */
LINKEDLISTITEM *LINKEDLIST_getAndRemoveTail(LINKEDLIST *pList)
{
    LINKEDLISTITEM *pItem = pList->pTail;

    LINKEDLIST_remove(pItem);
    return pItem;
}

/* 0x00140330 size 92 */
void LINKEDLIST_insert(LINKEDLIST *pList, LINKEDLISTITEM *pItem, void *pData)
{
    LINKEDLIST_insertBefore(pList, pList->pHead, pItem, pData);
}

/* 0x0014038c size 112 */
void LINKEDLIST_insertBefore(LINKEDLIST *pList, LINKEDLISTITEM *pPos, LINKEDLISTITEM *pItem,
                             void *pData)
{
    if (pItem == NULL)
        return;
    if (pPos == NULL)
        pPos = pList->pHead;
    pItem->pList = pList;
    pItem->pData = pData != NULL ? pData : pItem;
    pItem->pNext = pPos;
    pItem->pPrev = pPos != NULL ? pPos->pPrev : NULL;
    if (pItem->pNext != NULL)
        pItem->pNext->pPrev = pItem;
    if (pItem->pPrev != NULL)
        pItem->pPrev->pNext = pItem;
    if (pList->pHead == pPos)
        pList->pHead = pItem;
    if (pList->pTail == NULL)
        pList->pTail = pItem;
    pList->nCount++;
}

/* 0x001403fc size 124 */
void LINKEDLIST_insertAfter(LINKEDLIST *pList, LINKEDLISTITEM *pPos, LINKEDLISTITEM *pItem,
                            void *pData)
{
    if (pItem == NULL)
        return;
    if (pPos == NULL)
        pPos = pList->pTail;
    pItem->pList = pList;
    pItem->pData = pData != NULL ? pData : pItem;
    pItem->pNext = pPos != NULL ? pPos->pNext : NULL;
    pItem->pPrev = pPos;
    if (pItem->pNext != NULL)
        pItem->pNext->pPrev = pItem;
    if (pItem->pPrev != NULL)
        pItem->pPrev->pNext = pItem;
    if (pList->pHead == NULL)
        pList->pHead = pItem;
    if (pList->pTail == pPos)
        pList->pTail = pItem;
    pList->nCount++;
}

/* 0x00140478 size 96 */
void LINKEDLIST_insertTail(LINKEDLIST *pList, LINKEDLISTITEM *pItem, void *pData)
{
    LINKEDLIST_insertAfter(pList, NULL, pItem, pData);
}

/* 0x001404d8 size 252 */
void LINKEDLIST_insertSorted(LINKEDLIST *pList, LINKEDLIST_COMPARE fpCompare,
                             LINKEDLISTITEM *pItem, void *pData)
{
    LINKEDLISTITEM *pPos;

    if (pItem == NULL)
        return;
    /* the compare callback reads the new item's data */
    pItem->pData = pData != NULL ? pData : pItem;
    for (pPos = pList->pHead; pPos != NULL; pPos = pPos->pNext) {
        if (fpCompare(pItem, pPos) <= 0) {
            LINKEDLIST_insertBefore(pList, pPos, pItem, pData);
            return;
        }
    }
    LINKEDLIST_insertTail(pList, pItem, pData);
}

/* 0x001405d4 size 108 */
void LINKEDLIST_removeLink(LINKEDLISTITEM *pItem)
{
    LINKEDLIST *pList;

    if (pItem == NULL)
        return;
    pList = pItem->pList;
    if (pList != NULL) {
        pList->nCount--;
        if (pList->pHead == pItem)
            pList->pHead = pItem->pNext;
        if (pList->pTail == pItem)
            pList->pTail = pItem->pPrev;
        if (pItem->pNext != NULL)
            pItem->pNext->pPrev = pItem->pPrev;
        if (pItem->pPrev != NULL)
            pItem->pPrev->pNext = pItem->pNext;
        pItem->pList = NULL;
    }
    pItem->pNext = NULL;
    pItem->pPrev = NULL;
}

/* 0x00140640 size 168 */
LINKEDLISTITEM *LINKEDLIST_find(LINKEDLIST *pList, LINKEDLISTITEM *pStart, LINKEDLIST_FIND fpFind,
                                const void *pKey)
{
    LINKEDLISTITEM *pItem;

    if (pKey == NULL)
        return NULL;
    pItem = pStart != NULL ? pStart : pList->pHead;
    while (pItem != NULL) {
        if (fpFind == NULL) {
            if (pItem->pData == pKey)
                break;
        } else if (fpFind(pKey, pItem, &pItem)) {
            break;
        }
        pItem = pItem->pNext;
    }
    return pItem;
}

/* 0x001406e8 size 332 */
LINKEDLISTITEM *LINKEDLIST_findAndRemove(LINKEDLIST *pList, LINKEDLISTITEM *pStart,
                                         LINKEDLIST_FIND fpFind, const void *pKey)
{
    LINKEDLISTITEM *pItem = LINKEDLIST_find(pList, pStart, fpFind, pKey);

    LINKEDLIST_remove(pItem);
    return pItem;
}

/* 0x00140834 size 8 */
int64_t LINKEDLIST_size(const LINKEDLIST *pList)
{
    return pList->nCount;
}

/* 0x0014083c size 192 */
void LINKEDLIST_clear(LINKEDLIST *pList)
{
    LINKEDLISTITEM *pItem = pList->pHead;

    while (pItem != NULL) {
        LINKEDLISTITEM *pNext = pItem->pNext;

        LINKEDLIST_remove(pItem);
        pItem = pNext;
    }
}

/* 0x00140acc size 96 */
LINKEDLISTITEM *LINKEDLIST_navigation(LINKEDLIST *pList, LINKEDLIST_NAVIGATE fpNavigate,
                                      void *pParam)
{
    LINKEDLISTITEM *pItem;

    if (pList == NULL || fpNavigate == NULL)
        return NULL;
    for (pItem = pList->pHead; pItem != NULL; pItem = pItem->pNext) {
        if (fpNavigate(pItem->pData, pParam) == 0)
            return pItem;
    }
    return pList->pHead;
}

/* 0x001408fc size 12 */
void LINKEDLISTITEM_reset(LINKEDLISTITEM *pItem)
{
    pItem->pList = NULL;
    pItem->pData = NULL;
    pItem->pNext = NULL;
    pItem->pPrev = NULL;
}

/* 0x00140908 size 8 */
LINKEDLIST *LINKEDLISTITEM_getList(const LINKEDLISTITEM *pItem)
{
    return pItem->pList;
}

/* 0x00140910 size 8 */
void *LINKEDLISTITEM_getData(const LINKEDLISTITEM *pItem)
{
    return pItem->pData;
}

/* 0x00140918 size 8 */
LINKEDLISTITEM *LINKEDLISTITEM_getNext(const LINKEDLISTITEM *pItem)
{
    return pItem->pNext;
}

/* 0x00140920 size 8 */
LINKEDLISTITEM *LINKEDLISTITEM_getPrev(const LINKEDLISTITEM *pItem)
{
    return pItem->pPrev;
}

/* 0x00140928 size 232: swaps the item with the one before it */
void LINKEDLISTITEM_moveForward(LINKEDLISTITEM *pItem)
{
    LINKEDLISTITEM *pPrev;

    if (pItem == NULL || pItem->pList == NULL || pItem->pList->pHead == pItem)
        return;
    pPrev = pItem->pPrev;
    LINKEDLIST_removeLink(pPrev);
    LINKEDLIST_insertAfter(pItem->pList, pItem, pPrev, pPrev->pData);
}

/* 0x00140a10 size 188: swaps the item with the one after it */
void LINKEDLISTITEM_moveBackward(LINKEDLISTITEM *pItem)
{
    LINKEDLISTITEM *pNext;

    if (pItem == NULL || pItem->pList == NULL || pItem->pList->pTail == pItem)
        return;
    pNext = pItem->pNext;
    LINKEDLIST_removeLink(pItem);
    LINKEDLIST_insertAfter(pNext->pList, pNext, pItem, pItem->pData);
}

/* ---- Stack ---------------------------------------------------------------- */

/* 0x00142f68 size 76 */
void Stack_Create(LINKEDLIST *pStack)
{
    if (pStack == NULL) {
        Massert_Check(0, 0x11, "GEM_LIB_Stack.c", "");
        return;
    }
    LINKEDLIST_clear(pStack);
    LINKEDLIST_reset(pStack, MEM_Free, NULL);
}

/* 0x00142fb4 size 32 */
void Stack_Destroy(LINKEDLIST *pStack)
{
    if (pStack == NULL) {
        Massert_Check(0, 0x45, "GEM_LIB_Stack.c", "");
        return;
    }
    LINKEDLIST_clear(pStack);
}

/* 0x00142fd4 size 84 */
void Stack_Push(LINKEDLIST *pStack, void *pData)
{
    if (pStack == NULL) {
        Massert_Check(0, 0x1d, "GEM_LIB_Stack.c", "");
        return;
    }
    LINKEDLIST_insertBefore(pStack, NULL, MEM_Malloc(sizeof(LINKEDLISTITEM)), pData);
}

/* 0x00143028 size 92 */
void *Stack_Pop(LINKEDLIST *pStack)
{
    LINKEDLISTITEM *pItem;
    void *pData;

    if (pStack == NULL) {
        Massert_Check(0, 0x28, "GEM_LIB_Stack.c", "");
        return NULL;
    }
    pItem = LINKEDLIST_getHead(pStack);
    if (pItem == NULL)
        return NULL;
    pData = LINKEDLISTITEM_getData(pItem);
    LINKEDLIST_remove(pItem);
    return pData;
}

/* 0x00143084 size 64 */
void *Stack_GetTop(LINKEDLIST *pStack)
{
    LINKEDLISTITEM *pItem;

    if (pStack == NULL) {
        Massert_Check(0, 0x38, "GEM_LIB_Stack.c", "");
        return NULL;
    }
    pItem = LINKEDLIST_getHead(pStack);
    return pItem != NULL ? LINKEDLISTITEM_getData(pItem) : NULL;
}
