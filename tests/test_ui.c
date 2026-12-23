/*
 * UI framework (src/game/ui) without a window: containers, control tree and hit test, touch
 * dispatch (press, release, drag), input layers, cursor and button graph navigation, popup
 * screens and message box callbacks, number fields. Text layout: test_ui_text.c.
 */
#include <stdio.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/textinput.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "game/ui/ui_extern.h"
#include "game/ui/uidesc.h"
#include "platform/core_os.h"
#include "platform/vfs.h"
#include "game/sys/key.h"
#include "test_platform.h"

static int s_nFailed;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

/* ---- containers ----------------------------------------------------------- */

static int64_t compare_items(LINKEDLISTITEM *pNew, LINKEDLISTITEM *pItem)
{
    return *(int *)pNew->pData - *(int *)pItem->pData;
}

static int find_value(const void *pKey, LINKEDLISTITEM *pItem, LINKEDLISTITEM **ppFound)
{
    (void)ppFound;
    return *(const int *)pKey == *(int *)pItem->pData;
}

static void test_containers(void)
{
    LINKEDLIST list, stack = { 0 }; /* Stack_Create clears what was in it */
    LINKEDLISTITEM item[4];
    LINKEDLISTITEM *p;
    int aValue[4] = { 30, 10, 40, 20 };
    int aFixed[2];
    int nKey = 30;
    ARRAY arr;
    FVECTOR vec;
    int i;

    LINKEDLIST_reset(&list, NULL, NULL);
    for (i = 0; i < 4; i++) {
        LINKEDLISTITEM_reset(&item[i]);
        LINKEDLIST_insertSorted(&list, compare_items, &item[i], &aValue[i]);
    }
    CHECK(LINKEDLIST_size(&list) == 4);
    for (p = LINKEDLIST_getHead(&list), i = 10; p != NULL; p = LINKEDLISTITEM_getNext(p), i += 10)
        CHECK(*(int *)LINKEDLISTITEM_getData(p) == i);
    CHECK(i == 50);
    CHECK(LINKEDLIST_find(&list, NULL, find_value, &nKey) == &item[0]);
    LINKEDLIST_removeLink(&item[0]);
    CHECK(LINKEDLIST_size(&list) == 3 && LINKEDLISTITEM_getList(&item[0]) == NULL);
    CHECK(LINKEDLIST_find(&list, NULL, find_value, &nKey) == NULL);
    CHECK(LINKEDLISTITEM_getNext(&item[3]) == &item[2]);
    CHECK(LINKEDLIST_getAndRemoveHead(&list) == &item[1]);
    CHECK(LINKEDLIST_getAndRemoveTail(&list) == &item[2]);
    CHECK(LINKEDLIST_getHead(&list) == LINKEDLIST_getTail(&list));

    Stack_Create(&stack);
    Stack_Push(&stack, &aValue[0]);
    Stack_Push(&stack, &aValue[1]);
    CHECK(Stack_GetTop(&stack) == &aValue[1]);
    CHECK(Stack_Pop(&stack) == &aValue[1]);
    CHECK(Stack_Pop(&stack) == &aValue[0]);
    CHECK(Stack_Pop(&stack) == NULL);
    Stack_Destroy(&stack);

    memset(&arr, 0, sizeof(arr));
    Array_Create(&arr, sizeof(int), 2, NULL);
    for (i = 0; i < 4; i++) /* grows */
        CHECK(Array_Add(&arr, &aValue[i]) != NULL);
    CHECK(Array_GetCount(&arr) == 4);
    CHECK(memcmp(Array_GetData(&arr), aValue, sizeof(aValue)) == 0);
    Array_Delete(&arr, 1, 2);
    CHECK(Array_GetCount(&arr) == 2 && ((int *)Array_GetData(&arr))[1] == 20);
    Array_Destroy(&arr);
    memset(&arr, 0, sizeof(arr));
    Array_Create(&arr, sizeof(int), 2, aFixed);
    Array_Add(&arr, &aValue[0]);
    Array_Add(&arr, &aValue[1]);
    CHECK(Array_Add(&arr, &aValue[2]) == NULL); /* the caller's storage is full */
    CHECK(aFixed[0] == 30 && aFixed[1] == 10);
    Array_Destroy(&arr);

    memset(&vec, 0, sizeof(vec));
    fvector_createex(&vec, sizeof(int), 1, 2);
    for (i = 0; i < 4; i++)
        fvector_push_back(&vec, &aValue[i]);
    CHECK(vec.nCount == 4);
    CHECK(*(int *)fvector_begin(&vec) == 30 && *(int *)fvector_end(&vec) == 20);
    fvector_pop_back(&vec);
    CHECK(*(int *)fvector_end(&vec) == 40);
    fvector_clear(&vec);
}

/* ---- controls ------------------------------------------------------------- */

static int s_nExecuted;
static ControlObject *s_pExecuted;

static int64_t on_execute(ControlObject *pControl)
{
    s_nExecuted++;
    s_pExecuted = pControl;
    return CONTROL_HANDLED;
}

static int64_t touch(int64_t nInput, int x, int y)
{
    TOUCHPOINT point = { x, y, 0 };

    return TouchHandle_Event(InputLayer_GetRoot(), nInput, &point, NULL);
}

static void test_tree(void)
{
    ControlObject *pUI = InputLayer_GetUI();
    ControlObject *pGroup = UI_CreateGroupBaseControl(pUI, 100, 50, 300, 200);
    ControlObject *pA = ControlButton_Create(pGroup, on_execute);
    ControlObject *pB = ControlButton_Create(pGroup, on_execute);
    CONTROLBUTTON *pData = ControlObject_GetData(pB);
    UIRECT rect;

    ControlObject_SetRect(pA, 10, 10, 50, 30);
    ControlObject_SetRect(pB, 80, 10, 50, 30);
    ControlObject_SetValue(pB, 7);
    CHECK(ControlObject_GetCount(pGroup) == 2);
    CHECK(ControlObject_GetChild(pGroup, 1) == pB);
    CHECK(UI_GetChildIndex(pB, pGroup) == 1 && UI_GetChildIndex(pB, pUI) == -1);
    CHECK(ControlObject_IsAncestor(pB, pUI));
    rect = ControlObject_GetAbsoluteRect(pB);
    CHECK(rect.nX == 180 && rect.nY == 60 && rect.nW == 50 && rect.nH == 30);

    /* on release: only when the finger is still on the button */
    ControlObject_SetControlEventCallType(pB, CONTROL_CALL_ON_RELEASE);
    s_nExecuted = 0;
    CHECK(touch(CONTROL_INPUT_PRESS, 185, 65) != 0);
    CHECK(pData->nState == CONTROLBUTTON_PRESSED && s_nExecuted == 0);
    CHECK(TouchHandle_GetSelectedControl() == pB && UI_IsCursor(pB));
    touch(CONTROL_INPUT_RELEASE, 185, 65);
    CHECK(s_nExecuted == 1 && s_pExecuted == pB);
    CHECK(pData->nState != CONTROLBUTTON_PRESSED);
    touch(CONTROL_INPUT_PRESS, 185, 65);
    touch(CONTROL_INPUT_MOVE, 600, 400);
    touch(CONTROL_INPUT_RELEASE, 600, 400);
    CHECK(s_nExecuted == 1);
    CHECK(pData->nState != CONTROLBUTTON_PRESSED);

    /* on press */
    ControlObject_SetControlEventCallType(pA, CONTROL_CALL_ON_PRESS);
    touch(CONTROL_INPUT_PRESS, 111, 61);
    CHECK(s_nExecuted == 2 && s_pExecuted == pA);
    touch(CONTROL_INPUT_RELEASE, 111, 61);
    CHECK(s_nExecuted == 2);

    /* between the buttons, and with the group switched off */
    touch(CONTROL_INPUT_PRESS, 170, 65);
    touch(CONTROL_INPUT_RELEASE, 170, 65);
    CHECK(s_nExecuted == 2);
    ControlObject_SetActive(pGroup, 0);
    touch(CONTROL_INPUT_PRESS, 111, 61);
    touch(CONTROL_INPUT_RELEASE, 111, 61);
    CHECK(s_nExecuted == 2);
    ControlObject_SetActive(pGroup, 1);

    /* a menu control lies above the UI layer */
    {
        ControlObject *pMenu = ControlButton_Create(InputLayer_GetMenu(), on_execute);

        ControlObject_SetRect(pMenu, 100, 50, 300, 200);
        ControlObject_SetControlEventCallType(pMenu, CONTROL_CALL_ON_PRESS);
        touch(CONTROL_INPUT_PRESS, 111, 61);
        touch(CONTROL_INPUT_RELEASE, 111, 61);
        CHECK(s_nExecuted == 3 && s_pExecuted == pMenu);
        TouchHandle_DeleteControl(pMenu);
        CHECK(ControlObject_GetCount(InputLayer_GetMenu()) == 0);
    }

    TouchHandle_DeleteControl(pGroup); /* with the children */
    CHECK(ControlObject_GetCount(pUI) == 0);
    CHECK(TouchHandle_GetSelectedControl() == NULL);
}

static int s_nDrops, s_nMoveEnds;
static ControlObject *s_pDropped;

static int64_t slot_proc(ControlObject *pControl, int64_t nEvent, const TOUCHPOINT *pPoint,
                         void *pParam)
{
    (void)pControl;
    (void)pPoint;
    if (nEvent == CONTROL_EVENT_DROP) {
        s_nDrops++;
        s_pDropped = ((TOUCHDROP *)pParam)->pSource;
    } else if (nEvent == CONTROL_EVENT_MOVEEND) {
        s_nMoveEnds++;
    }
    return CONTROL_HANDLED;
}

/* An item slot dragged onto another one. */
static void test_drag(void)
{
    ControlObject *pGroup = UI_CreateGroupBaseControl(InputLayer_GetUI(), 0, 0, 400, 100);
    ControlObject *pFrom = ControlItem_Create(pGroup, 0, 0, slot_proc);
    ControlObject *pTo = ControlItem_Create(pGroup, 200, 0, slot_proc);

    touch(CONTROL_INPUT_PRESS, 20, 20);
    CHECK(TouchHandle_GetMovingControl() == pFrom);
    touch(CONTROL_INPUT_MOVE, 120, 20);
    touch(CONTROL_INPUT_MOVE, 220, 20);
    CHECK(TouchHandle_GetMoveOnControl() == pTo);
    touch(CONTROL_INPUT_RELEASE, 220, 20);
    CHECK(s_nDrops == 1 && s_pDropped == pFrom);
    CHECK(TouchHandle_GetMovingControl() == NULL);
    CHECK(ControlObject_GetAbsoluteRect(pFrom).nX == 200); /* stays with the finger */

    /* dropped on nothing: MOVEEND */
    ControlObject_SetPoint(pFrom, 0, 0);
    touch(CONTROL_INPUT_PRESS, 20, 20);
    touch(CONTROL_INPUT_MOVE, 120, 20);
    touch(CONTROL_INPUT_MOVE, 120, 300);
    touch(CONTROL_INPUT_RELEASE, 120, 300);
    CHECK(s_nDrops == 1 && s_nMoveEnds == 1);
    CHECK(TouchHandle_GetMovingControl() == NULL);
    TouchHandle_DeleteControl(pGroup);
}

/* ---- navigation ----------------------------------------------------------- */

static int s_nSelects;

static void on_select(UI_BUTTON_NODE *pNode)
{
    (void)pNode;
    s_nSelects++;
}

/* What the screens do with an arrow key. */
static void graph_key(UI_BUTTON_GRAPH *pGraph, int nCode)
{
    if (KEYSET_HasCodeImpl(nCode, UIKEY_LEFT))
        UI_BUTTON_GRAPH_MoveSkipInactive(pGraph, UI_BUTTON_GRAPH_MoveLeft);
    else if (KEYSET_HasCodeImpl(nCode, UIKEY_RIGHT))
        UI_BUTTON_GRAPH_MoveSkipInactive(pGraph, UI_BUTTON_GRAPH_MoveRight);
}

static void test_navigation(void)
{
    ControlObject *pGroup = UI_CreateGroupBaseControl(InputLayer_GetUI(), 0, 0, 400, 100);
    ControlObject *apButton[3];
    UI_BUTTON_NODE aNode[3];
    UI_BUTTON_GRAPH graph = { &aNode[0], on_select, NULL };
    int i;

    KEYSYSTEM_Create(0);
    memset(aNode, 0, sizeof(aNode));
    for (i = 0; i < 3; i++) {
        apButton[i] = ControlButton_Create(pGroup, on_execute);
        ControlObject_SetRect(apButton[i], i * 100, 0, 90, 50);
        ControlObject_SetFocusType(apButton[i], 1);
        aNode[i].pControl = apButton[i];
    }
    ControlObject_SetCursor(pGroup, 0);
    CHECK(ControlObject_GetCursor(pGroup) == apButton[0]);
    ControlObject_GetNextCursor(pGroup);
    CHECK(ControlObject_GetCursor(pGroup) == apButton[1]);
    ControlObject_GetNextCursor(pGroup);
    ControlObject_SetCursorType(pGroup, CONTROL_CURSOR_LOOP);
    ControlObject_GetNextCursor(pGroup);
    CHECK(ControlObject_GetCursor(pGroup) == apButton[0]);
    ControlObject_GetPrevCursor(pGroup);
    CHECK(ControlObject_GetCursor(pGroup) == apButton[2]);
    ControlObject_SetCursorType(pGroup, CONTROL_CURSOR_STOP);
    ControlObject_GetNextCursor(pGroup);
    CHECK(ControlObject_GetCursor(pGroup) == apButton[2]);

    UI_BUTTON_NODE_LinkNodeLeftRight(&aNode[0], &aNode[1]);
    UI_BUTTON_NODE_LinkNodeLeftRight(&aNode[1], &aNode[2]);
    graph_key(&graph, KEYSET_nData[KEYSET_RIGHT][0]);
    CHECK(graph.pCurrent == &aNode[1] && s_nSelects == 1);
    graph_key(&graph, KEYSET_nData[KEYSET_LEFT][0]);
    CHECK(graph.pCurrent == &aNode[0]);
    ControlObject_SetActive(apButton[1], 0);
    graph_key(&graph, KEYSET_nData[KEYSET_RIGHT][0]); /* over the inactive one */
    CHECK(graph.pCurrent == &aNode[2]);
    graph_key(&graph, KEYSET_nData[KEYSET_RIGHT][0]);
    CHECK(graph.pCurrent == &aNode[2]);
    ControlObject_SetActive(apButton[2], 0);
    graph.pCurrent = &aNode[0];
    graph_key(&graph, KEYSET_nData[KEYSET_RIGHT][0]); /* nothing active on that side */
    CHECK(graph.pCurrent == &aNode[0]);
    TouchHandle_DeleteControl(pGroup);
}

/* ---- popups --------------------------------------------------------------- */

static int s_nOK, s_nCancel;
static intptr_t s_nPopupParam;

static void on_ok(intptr_t nParam)
{
    s_nOK++;
    s_nPopupParam = nParam;
}

static void on_cancel(intptr_t nParam)
{
    (void)nParam;
    s_nCancel++;
}

static void open_yesno(void)
{
    /* CreateYesNo less the text, whose picture needs OpenGL */
    UIPopupMsg_CreateDisplayFree(UIPOPUPMSG_YESNO, NULL, 42);
    UIPopupMsg_SetLayout(UIPOPUPMSG_RECT, 0);
    UIPopupMsg_CreateButtonControl(UIPOPUPMSG_YESNO, UIPOPUPMSG_RECT);
    UIPopupMsg_fpOK = on_ok;
    UIPopupMsg_fpCancel = on_cancel;
}

static void popup_touch(int nType, const ControlObject *pControl)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);
    TOUCHPOINT point = { rect.nX + rect.nW / 2, rect.nY + rect.nH / 2, 0 };

    UIPopupMsg_Event(nType, (intptr_t)&point, 0);
}

static void test_popup(void)
{
    ControlObject *pOK, *pCancel;

    UIPopupMsg_Init();
    open_yesno();
    CHECK(UIPopupMsg_bOn == 1);
    pOK = UIPopupMsg_GetOKButtonControl();
    pCancel = UIPopupMsg_GetCancelButtonControl();
    CHECK(pOK != NULL && pCancel != NULL && pOK != pCancel);
    CHECK(ControlButton_GetDrawSubID(pOK) == 5 && ControlButton_GetDrawSubID(pCancel) == 6);

    UIPopupMsg_i32EventWaitFrame = 1; /* deaf for a frame */
    popup_touch(CONTROL_INPUT_PRESS, pOK);
    popup_touch(CONTROL_INPUT_RELEASE, pOK);
    CHECK(s_nOK == 0);
    UIPopupMsg_Process();
    popup_touch(CONTROL_INPUT_PRESS, pOK);
    CHECK(s_nOK == 0);
    popup_touch(CONTROL_INPUT_RELEASE, pOK);
    CHECK(s_nOK == 1 && s_nCancel == 0 && s_nPopupParam == 42);
    CHECK(UIPopupMsg_bOn == 0 && UIPopupMsg_GetBaseControl() == NULL);
    CHECK(ControlObject_GetCount(InputLayer_GetMenu()) == 0);

    open_yesno();
    pCancel = UIPopupMsg_GetCancelButtonControl();
    popup_touch(CONTROL_INPUT_PRESS, pCancel);
    popup_touch(CONTROL_INPUT_RELEASE, pCancel);
    CHECK(s_nOK == 1 && s_nCancel == 1 && UIPopupMsg_bOn == 0);

    /* popup screens: the stack and the queue */
    POPUPSTATE_Create(5);
    UI_PopupProcessCreate();
    CHECK(!POPUPSTATE_Exist() && POPUPSTATE_GetCurrentID() == -1);
    CHECK(UI_PopupProcess() == 0);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_NPC);
    UI_SetPopupProcessInfo(UIPOPUPPROCESS_PUSH, POPUP_SC_NPC); /* ignored */
    CHECK(!POPUPSTATE_Exist());
    CHECK(UI_PopupProcess() == 1);
    POPUPSTATE_Clear();
    CHECK(!POPUPSTATE_Exist());
    UI_PopupProcessDestroy();
    POPUPSTATE_Destroy();
}

/* ---- description box ------------------------------------------------------ */

static void test_desc(void)
{
    ControlObject *pParent = UI_CreateGroupBaseControl(InputLayer_GetMenu(), 0, 0, 409, 420);
    ControlObject *apButton[2];

    UIDesc_Init();
    UIDesc_CreateControl(pParent, UIDESC_ITEM);
    CHECK(UIDesc_GetControl() == pParent && UIDesc_IsOn());
    CHECK(ControlObject_GetCount(pParent) == 3); /* text, close button, menu */
    UIDesc_AddMenuButton(&apButton[0], on_execute, 1);
    UIDesc_AddMenuButton(&apButton[1], on_execute, 1);
    UIDesc_SetMenuButtonRect();
    CHECK(ControlObject_GetRelativeRect(apButton[0]).nX == 64);
    CHECK(ControlObject_GetRelativeRect(apButton[1]).nX == 190);
    UIDesc_SetItemDescControlRect(1);
    CHECK(ControlObject_GetAbsoluteRect(pParent).nX == 496);
    CHECK(ControlObject_GetAbsoluteRect(pParent).nW == 409);
    touch(CONTROL_INPUT_PRESS, 496 + 360, 133 + 10);
    touch(CONTROL_INPUT_RELEASE, 496 + 360, 133 + 10);
    CHECK(!UIDesc_IsOn());
    UIDesc_SetOn();
    CHECK(UIDesc_IsOn());
    TouchHandle_DeleteControl(pParent);
    UIDesc_FreeParentControl();
    CHECK(!UIDesc_IsOn());
}

/* ---- input fields --------------------------------------------------------- */

static int s_nChanges;

static void on_change(TEXTINPUT *pInput)
{
    (void)pInput;
    s_nChanges++;
}

static void test_input(void)
{
    TEXTINPUT *pInput;

    TEXTCTRLSYSTEM2_Create();
    TEXTINPUTSYSTEM_Create();
    CHECK(TEXTINPUTSYSTEM_GetVirtualKeyPad(530 + 75, 105) == '2');
    CHECK(TEXTINPUTSYSTEM_GetVirtualKeyPad(530 + 5, 100 + 215) == TEXTINPUT_KEY_DELETE);
    CHECK(TEXTINPUTSYSTEM_GetVirtualKeyPad(10, 10) == -1);

    CHECK(TEXTINPUTSYSTEM_Begin());
    pInput = TEXTINPUTSYSTEM_Allocate();
    CHECK(pInput != NULL && TEXTINPUTSYSTEM_Allocate() != pInput);
    pInput->nMode = TEXTINPUT_MODE_NUMBER;
    pInput->bAlwaysEdit = 1;
    TEXTINPUT_SetDigitNumber(pInput, 2);
    CHECK(pInput->nMaxNumber == 99);
    TEXTINPUTSYSTEM_FocusOn(pInput);
    TEXTINPUTSYSTEM_fpOnChange = on_change;
    TEXTINPUTSYSTEM_OnEvent(CONTROL_INPUT_KEYPRESS, '1');
    TEXTINPUTSYSTEM_OnEvent(CONTROL_INPUT_KEYPRESS, '2');
    TEXTINPUTSYSTEM_OnEvent(CONTROL_INPUT_KEYPRESS, '3'); /* over the maximum */
    CHECK(pInput->nNumber == 12 && strcmp(TEXTINPUTSYSTEM_GetText(pInput), "12") == 0);
    CHECK(s_nChanges == 2);
    TEXTINPUTSYSTEM_OnEvent(CONTROL_INPUT_KEYPRESS, TEXTINPUT_KEY_DELETE);
    TEXTINPUTSYSTEM_OnEvent(CONTROL_INPUT_KEYPRESS, TEXTINPUT_KEY_DELETE);
    CHECK(pInput->nNumber == 0 && pInput->szText[0] == '\0');

    pInput->nMode = TEXTINPUT_MODE_TEXT;
    TEXTINPUTSYSTEM_SetText(pInput, "abc");
    TEXTINPUTSYSTEM_SetEditModeOn(); /* must come back */
    CHECK(TEXTINPUTSYSTEM_IsEditMode() && pInput->nCursor == 3);
    TEXTINPUTSYSTEM_SetEditModeOff();
    TEXTINPUTSYSTEM_Free(pInput);
    TEXTINPUTSYSTEM_End();
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    core_os_mkdir("test_ui_dir");
    vfs_init("test_ui_dir", "test_ui_dir");
    test_platform_init(960, 640);
    MEM_Create();
    test_containers();
    TouchHandle_Create();
    CHECK(InputLayer_Create() != NULL);
    CHECK(ControlObject_GetCount(InputLayer_GetRoot()) == 6);
    CHECK(ControlObject_GetHead(InputLayer_GetRoot()) == InputLayer_GetMenu());
    test_tree();
    test_drag();
    test_navigation();
    test_popup();
    test_desc();
    test_input();
    InputLayer_Destroy();
    TouchHandle_Destroy();
    if (s_nFailed == 0)
        printf("ui: all checks passed\n");
    return s_nFailed == 0 ? 0 : 1;
}
