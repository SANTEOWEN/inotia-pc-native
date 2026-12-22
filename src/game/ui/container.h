/* container.h - the small containers of the GEM UI library:
 *
 *   LINKEDLIST      intrusive doubly linked list with a count and two free
 *                   callbacks (ControlObject trees, popup stacks)
 *   Stack           a LINKEDLIST used as a stack, items from MEM_Malloc
 *   Array           flat array of fixed-size elements, optionally growing
 *   ArrayStack      Array used as a stack
 *   fvector         vector of malloc'ed element copies (TEXTCTRL2 units)
 *   Rect            64-bit rectangles
 */
#ifndef INOTIA_GAME_UI_CONTAINER_H
#define INOTIA_GAME_UI_CONTAINER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- LINKEDLIST ----------------------------------------------------------- */
typedef struct LINKEDLIST     LINKEDLIST;
typedef struct LINKEDLISTITEM LINKEDLISTITEM;

typedef void (*LINKEDLIST_FREEITEM)(void *pItem);
typedef void (*LINKEDLIST_FREEDATA)(void *pData);
/* Order of a new item against one in the list: <= 0 puts it in front. */
typedef int64_t (*LINKEDLIST_COMPARE)(LINKEDLISTITEM *pNew, LINKEDLISTITEM *pItem);
/* Search callback: nonzero = found; it may store another item in *ppFound. */
typedef int (*LINKEDLIST_FIND)(const void *pKey, LINKEDLISTITEM *pItem, LINKEDLISTITEM **ppFound);
/* Navigation callback: 0 stops at this item. */
typedef int64_t (*LINKEDLIST_NAVIGATE)(void *pData, void *pParam);

struct LINKEDLIST {             /* 0x28 bytes in the original */
    LINKEDLISTITEM     *pHead;
    LINKEDLISTITEM     *pTail;
    int64_t             nCount;
    LINKEDLIST_FREEITEM fpFreeItem; /* called last on a removed item */
    LINKEDLIST_FREEDATA fpFreeData; /* called first, on the item's data */
};

struct LINKEDLISTITEM {         /* 0x20 bytes in the original */
    LINKEDLIST     *pList;      /* NULL while not in a list */
    void           *pData;      /* the item itself when inserted without data */
    LINKEDLISTITEM *pNext;
    LINKEDLISTITEM *pPrev;
};

void            LINKEDLIST_reset(LINKEDLIST *pList, LINKEDLIST_FREEITEM fpFreeItem,
                                 LINKEDLIST_FREEDATA fpFreeData);
LINKEDLISTITEM *LINKEDLIST_getHead(const LINKEDLIST *pList);
LINKEDLISTITEM *LINKEDLIST_getAndRemoveHead(LINKEDLIST *pList);
void            LINKEDLIST_remove(LINKEDLISTITEM *pItem); /* unlinks and frees */
LINKEDLISTITEM *LINKEDLIST_getTail(const LINKEDLIST *pList);
LINKEDLISTITEM *LINKEDLIST_getAndRemoveTail(LINKEDLIST *pList);
void            LINKEDLIST_insert(LINKEDLIST *pList, LINKEDLISTITEM *pItem, void *pData);
void            LINKEDLIST_insertBefore(LINKEDLIST *pList, LINKEDLISTITEM *pPos,
                                        LINKEDLISTITEM *pItem, void *pData);
void            LINKEDLIST_insertAfter(LINKEDLIST *pList, LINKEDLISTITEM *pPos,
                                       LINKEDLISTITEM *pItem, void *pData);
void            LINKEDLIST_insertTail(LINKEDLIST *pList, LINKEDLISTITEM *pItem, void *pData);
void            LINKEDLIST_insertSorted(LINKEDLIST *pList, LINKEDLIST_COMPARE fpCompare,
                                        LINKEDLISTITEM *pItem, void *pData);
void            LINKEDLIST_removeLink(LINKEDLISTITEM *pItem); /* unlinks, frees nothing */
LINKEDLISTITEM *LINKEDLIST_find(LINKEDLIST *pList, LINKEDLISTITEM *pStart,
                                LINKEDLIST_FIND fpFind, const void *pKey);
LINKEDLISTITEM *LINKEDLIST_findAndRemove(LINKEDLIST *pList, LINKEDLISTITEM *pStart,
                                         LINKEDLIST_FIND fpFind, const void *pKey);
int64_t         LINKEDLIST_size(const LINKEDLIST *pList);
void            LINKEDLIST_clear(LINKEDLIST *pList);
LINKEDLISTITEM *LINKEDLIST_navigation(LINKEDLIST *pList, LINKEDLIST_NAVIGATE fpNavigate,
                                      void *pParam);

void            LINKEDLISTITEM_reset(LINKEDLISTITEM *pItem);
LINKEDLIST     *LINKEDLISTITEM_getList(const LINKEDLISTITEM *pItem);
void           *LINKEDLISTITEM_getData(const LINKEDLISTITEM *pItem);
LINKEDLISTITEM *LINKEDLISTITEM_getNext(const LINKEDLISTITEM *pItem);
LINKEDLISTITEM *LINKEDLISTITEM_getPrev(const LINKEDLISTITEM *pItem);
void            LINKEDLISTITEM_moveForward(LINKEDLISTITEM *pItem);
void            LINKEDLISTITEM_moveBackward(LINKEDLISTITEM *pItem);

/* ---- Stack ---------------------------------------------------------------- */
void  Stack_Create(LINKEDLIST *pStack);
void  Stack_Destroy(LINKEDLIST *pStack);
void  Stack_Push(LINKEDLIST *pStack, void *pData);
void *Stack_Pop(LINKEDLIST *pStack);
void *Stack_GetTop(LINKEDLIST *pStack);

/* ---- Array ---------------------------------------------------------------- */
enum {
    ARRAY_STATE_INIT     = 1, /* no storage */
    ARRAY_STATE_OWNED    = 2, /* MEM_Malloc storage, grows */
    ARRAY_STATE_EXTERNAL = 3  /* caller's storage, fixed size */
};

typedef struct ARRAY {   /* 0x20 bytes in the original */
    int64_t  nState;     /* ARRAY_STATE_*; 0 before the first Create */
    uint32_t nCount;
    uint32_t nMax;
    uint32_t nBytes;     /* nMax * nElemSize */
    uint32_t nElemSize;
    uint8_t *pData;
} ARRAY;

void  Array_Init(ARRAY *pArray);
int   Array_IsValid(const ARRAY *pArray);
int   Array_Create(ARRAY *pArray, int nElemSize, int nMax, void *pBuffer);
void  Array_Destroy(ARRAY *pArray);
void *Array_Add(ARRAY *pArray, const void *pElem); /* the new slot, NULL when full */
void *Array_Delete(ARRAY *pArray, unsigned nIndex, int nCount);
void *Array_GetData(const ARRAY *pArray);
int   Array_GetMaxSize(const ARRAY *pArray);
int   Array_GetCount(const ARRAY *pArray);
int   Array_ResetData(ARRAY *pArray); /* the count before the reset */

int   ArrayStack_Create(ARRAY *pArray, int nElemSize, int nMax);
void *ArrayStack_Push(ARRAY *pArray, const void *pElem);
void *ArrayStack_Pop(ARRAY *pArray); /* the popped slot, valid until the next push */
void *ArrayStack_GetTop(const ARRAY *pArray);
void  ArrayStack_Destroy(ARRAY *pArray);

/* ---- fvector -------------------------------------------------------------- */
typedef struct FVECTOR { /* 0x18 bytes in the original */
    int    nElemSize;
    int    nCapacity;
    int    nCount;
    int    nGrowBy;
    void **ppElem;       /* one malloc'ed copy per element */
} FVECTOR;

void  fvector_init_elementaddr(void **ppElem, int nCount);
int   fvector_createex(FVECTOR *pVector, int nElemSize, int nCapacity, int nGrowBy);
int   fvector_create(FVECTOR *pVector); /* 4-byte elements, 4 slots, grows by 4 */
int   fvector_grow(FVECTOR *pVector);
int   fvector_insert(FVECTOR *pVector, int nIndex, const void *pElem);
void  fvector_push_back(FVECTOR *pVector, const void *pElem);
void  fvector_pop_back(FVECTOR *pVector);
void  fvector_clear(FVECTOR *pVector); /* frees everything; createex to reuse */
void *fvector_begin(const FVECTOR *pVector);
void *fvector_end(const FVECTOR *pVector); /* the last element, not one past it */
void *fvector_getelement(const FVECTOR *pVector, int nIndex); /* unchecked */
void *fvector_at(const FVECTOR *pVector, int nIndex);         /* NULL when outside */
void  fvector_erase(FVECTOR *pVector, int nIndex, int nCount);

/* ---- Rect ----------------------------------------------------------------- */
typedef struct UIPOINT {
    int64_t nX;
    int64_t nY;
} UIPOINT;

/* "Relative" form: x, y, width, height. */
typedef struct UIRECT {
    int64_t nX;
    int64_t nY;
    int64_t nW;
    int64_t nH;
} UIRECT;

/* "Absolute" form: left, top, right, bottom (inclusive). */
typedef struct UIBOX {
    int64_t nX1;
    int64_t nY1;
    int64_t nX2;
    int64_t nY2;
} UIBOX;

void    Rect_MergeRelative(UIRECT *pDst, const UIRECT *pSrc);
void    Rect_MergeAbsolute(UIBOX *pDst, const UIBOX *pSrc);
int     Rect_IsIntersect(const UIBOX *pA, const UIBOX *pB);
int64_t Rect_Distance(const UIBOX *pA, const UIBOX *pB); /* x gap + y gap */
int     Rect_RToA(const UIRECT *pSrc, UIBOX *pDst);
int64_t Rect_GetIntersectionArea(const UIBOX *pA, const UIBOX *pB);
int     Rect_IncludePointRelative(const UIRECT *pRect, int64_t nX, int64_t nY);
int     Rect_IncludePointAbsolute(const UIBOX *pBox, int64_t nX, int64_t nY);

int     Point_IsAdjacent(int64_t nX1, int64_t nY1, int64_t nX2, int64_t nY2);
void    Point_ChangeGameBufferPosToUIBufferPos(int *pnX, int *pnY);

#ifdef __cplusplus
}
#endif
#endif
