/* POPUPSTATE_*: the stack of popup screens. */
#include "game/ui/popup.h"
#include "game/ui/ui_extern.h"

#define POPUPSTATE_ENTRY(name)                                                                     \
    { POPUP_SC_##name, 1, 1, Scene_Init_POPUP_SC_##name, Scene_Process_POPUP_SC_##name, NULL,      \
      Scene_Terminate_POPUP_SC_##name, Scene_Resume_POPUP_SC_##name,                               \
      Scene_Event_POPUP_SC_##name },

/* 0x2d72f0 */
const POPUPSTATE g_sPopupStateList[POPUP_SC_COUNT] = { POPUPSTATE_SCREENS(POPUPSTATE_ENTRY) };

ARRAY g_arrPopupStack;

/* Resumes and draws all popups, bottom to top. */
static void PopupState_RedrawAll(void)
{
    POPUPSTATE *pState = Array_GetData(&g_arrPopupStack);
    int nCount = Array_GetCount(&g_arrPopupStack);
    int i;

    for (i = 0; i < nCount; i++) {
        if (pState[i].fpResume != NULL)
            pState[i].fpResume();
        if (pState[i].fpProcess != NULL)
            pState[i].fpProcess();
    }
}

/* 0x1d6f1c size 24 */
void POPUPSTATE_Create(int nMax)
{
    ArrayStack_Create(&g_arrPopupStack, sizeof(POPUPSTATE), nMax);
}

/* 0x1d6f34 size 84 */
void POPUPSTATE_Destroy(void)
{
    POPUPSTATE *pState;

    while ((pState = ArrayStack_Pop(&g_arrPopupStack)) != NULL) {
        if (pState->fpTerminate != NULL)
            pState->fpTerminate();
    }
    ArrayStack_Destroy(&g_arrPopupStack);
}

/* 0x1d6f88 size 228 */
POPUPSTATE *POPUPSTATE_PopInternal(int bDraw)
{
    POPUPSTATE *pState = ArrayStack_Pop(&g_arrPopupStack);
    POPUPSTATE *pTop = NULL;

    if (pState != NULL) {
        if (pState->fpTerminate != NULL)
            pState->fpTerminate();
        pTop = ArrayStack_GetTop(&g_arrPopupStack);
    }
    if (bDraw) {
        if (STATE_fpResume != NULL)
            STATE_fpResume();
        if (STATE_fpProcess != NULL) /* PORT: unchecked in the original */
            STATE_fpProcess();
        PopupState_RedrawAll();
    }
    return pTop;
}

/* 0x1d706c size 36 */
unsigned char POPUPSTATE_Exist(void)
{
    return ArrayStack_GetTop(&g_arrPopupStack) != NULL;
}

/* 0x1d7090 size 48 */
int64_t POPUPSTATE_GetCurrentID(void)
{
    const POPUPSTATE *pState = ArrayStack_GetTop(&g_arrPopupStack);

    return pState != NULL ? pState->nID : -1;
}

/* 0x1d70c0 size 8 */
void POPUPSTATE_SetClearDrawFlag(POPUPSTATE *pState, int bClearDraw)
{
    if (pState != NULL) /* PORT: a failed push crashes the original */
        pState->bClearDraw = (uint8_t)bClearDraw;
}

/* 0x1d70c8 size 172: runs the screen's Init first, so what that opens lies
 * below it */
POPUPSTATE *POPUPSTATE_Push(int64_t nID)
{
    POPUPSTATE state;

    if (nID < 0 || nID >= POPUP_SC_COUNT) /* PORT: no check in the original */
        return NULL;
    state = g_sPopupStateList[nID];
    if (state.fpInit == NULL)
        return NULL;
    state.fpInit();
    ArrayStack_Push(&g_arrPopupStack, &state);
    return ArrayStack_GetTop(&g_arrPopupStack);
}

/* 0x1d7174 size 8 */
void POPUPSTATE_SetEvent(POPUPSTATE *pState, POPUPSTATE_EVENTPROC fpEvent)
{
    pState->fpEvent = fpEvent;
}

/* 0x1d717c size 8 */
void POPUPSTATE_Pop(void)
{
    POPUPSTATE_PopInternal(1);
}

/* 0x1d7184 size 48 */
void POPUPSTATE_Process(void)
{
    const POPUPSTATE *pState = ArrayStack_GetTop(&g_arrPopupStack);

    if (pState != NULL && pState->fpProcess != NULL)
        pState->fpProcess();
}

/* 0x1d71b4 size 100 */
unsigned char POPUPSTATE_Event(int64_t nType, intptr_t nParam, int64_t nParam2)
{
    const POPUPSTATE *pState = ArrayStack_GetTop(&g_arrPopupStack);

    if (pState == NULL || pState->fpEvent == NULL)
        return 0;
    return pState->fpEvent(nType, nParam, nParam2) >= 0;
}

/* 0x1d7218 size 76 */
void POPUPSTATE_Clear(void)
{
    const POPUPSTATE *pState;

    while ((pState = ArrayStack_GetTop(&g_arrPopupStack)) != NULL)
        POPUPSTATE_PopInternal(pState->bClearDraw);
}

/* 0x1d7264 size 108 */
void POPUPSTATE_DrawGameMenuBack(void)
{
    PopupState_RedrawAll();
}
