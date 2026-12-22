/* GameUIStack_*: a stack of controls below one root control; only the top one
 * is active. */
#include "game/ui/ui.h"

static ControlObject *g_pStackRoot; /* 0x2dec98 */
static LINKEDLIST    *g_pStack;     /* 0x2deca0: the root's child list */

/* 0x13f8e8 size 112 */
ControlObject *GameUIStack_Create(int64_t nID, int64_t nDepth)
{
    if (ControlObject_FindByID(ControlObject_GetRoot(), nID) != NULL)
        return NULL;
    if (g_pStackRoot == NULL)
        g_pStackRoot = ControlObject_CreateRootControl(nDepth, 0, 0, NULL);
    g_pStack = ControlObject_GetChildList(g_pStackRoot);
    Stack_Create(g_pStack);
    return g_pStackRoot;
}

/* 0x13f958 size 132 */
int64_t GameUIStack_Push(ControlObject *pControl)
{
    ControlObject *pTop;
    int64_t nID = -1;

    if (pControl == NULL)
        return -1;
    pTop = Stack_GetTop(g_pStack);
    if (pTop != NULL) {
        nID = ControlObject_GetID(pTop);
        ControlObject_SetActive(pTop, 0);
    }
    Stack_Push(g_pStack, pControl);
    g_pStackRoot->nChildCount++;
    return nID;
}

/* Deletes the top and activates the one below. */
static int64_t GameUIStack_DropTop(void)
{
    ControlObject *pTop = Stack_Pop(g_pStack);

    if (pTop == NULL)
        return -1;
    ControlObject_Delete(&pTop);
    pTop = Stack_GetTop(g_pStack);
    if (pTop == NULL)
        return -1;
    ControlObject_SetActive(pTop, 1);
    return ControlObject_GetID(pTop);
}

/* 0x13f9dc size 168 */
int64_t GameUIStack_Pop(int64_t nID)
{
    if (nID >= 0 && ControlObject_GetID(Stack_GetTop(g_pStack)) != nID)
        return -1;
    return GameUIStack_DropTop();
}

/* 0x13fa84 size 12 */
ControlObject *GameUIStack_GetTop(void)
{
    return Stack_GetTop(g_pStack);
}

/* 0x13fa90 size 168 */
void GameUIStack_Destroy(void)
{
    if (g_pStack == NULL) /* PORT: never created */
        return;
    while (GameUIStack_DropTop() >= 0)
        ;
    if (g_pStackRoot != NULL) {
        LINKEDLIST_clear(g_pStack);
        ControlObject_Delete(&g_pStackRoot);
        g_pStack = NULL; /* PORT: was left pointing into the deleted root */
    }
}
