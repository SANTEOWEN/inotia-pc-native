/* ControlItem_* (inventory slots) and ControlSkill_* (skill icons). */
#include <string.h>

#include "game/core/mem.h"
#include "game/ui/touch.h"
#include "game/ui/ui_extern.h"

#define CONTROLITEM_SIZE  0x4a
#define CONTROLSKILL_SIZE 0x4b

/* IMGSYS image and parts of the coloured slot frames */
#define ITEMFRAME_IMAGE      0x10
#define ITEMFRAME_LOC_RARITY 4 /* + rarity 1..4 */
#define ITEMFRAME_LOC_SECOND 9
#define ITEMFRAME_LOC_FIRST  10

/* ---- ControlItem ---------------------------------------------------------- */

/* 0x14b7a4 size 4 */
int64_t ControlItem_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                              void *pParam2)
{
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* 0x14b7a8 size 232 */
ControlObject *ControlItem_Create(ControlObject *pParent, int64_t x, int64_t y,
                                  CONTROL_CONTROLPROC fpControlProc)
{
    ControlObject *pControl =
        ControlObject_AddControlObject(pParent, 0, 0, 3, ControlItem_EventProc);
    CONTROLITEM *pSlot;

    ControlObject_SetControlProc(pControl, fpControlProc);
    ControlObject_SetDeleteProc(pControl, ControlItem_Delete);
    ControlObject_SetUserType(pControl, CONTROL_USERTYPE_ITEM);
    ControlObject_SetRect(pControl, x, y, CONTROLITEM_SIZE, CONTROLITEM_SIZE);
    TouchHandle_UnuseControlEventMovePointer(pControl);

    pSlot = MEM_Malloc(sizeof(*pSlot));
    ControlObject_SetData(pControl, pSlot);
    memset(pSlot, 0, sizeof(*pSlot));
    return pControl;
}

/* 0x14b890 size 32 */
int ControlItem_Delete(ControlObject *pControl)
{
    if (pControl != NULL)
        MEM_Free(ControlObject_GetData(pControl));
    return 1;
}

/* 0x14b8b0 size 60 */
void ControlItem_SetItem(ControlObject *pControl, struct ITEM *pItem)
{
    if (pControl != NULL && ControlObject_GetUserType(pControl) == CONTROL_USERTYPE_ITEM) {
        CONTROLITEM *pSlot = ControlObject_GetData(pControl);

        pSlot->pItem = pItem;
    }
}

/* 0x14b8ec size 64: NULL for an empty slot or another kind of control */
struct ITEM *ControlItem_GetItem(const ControlObject *pControl)
{
    const CONTROLITEM *pSlot;

    if (pControl == NULL || ControlObject_GetUserType(pControl) != CONTROL_USERTYPE_ITEM)
        return NULL;
    pSlot = ControlObject_GetData(pControl);
    return pSlot->pItem;
}

/* 0x14b92c size 36 */
void ContorlItem_SetState(ControlObject *pControl, int nState)
{
    CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    pSlot->nState = (uint8_t)nState;
}

/* 0x14b950 size 24 */
int ControlItem_GetState(const ControlObject *pControl)
{
    const CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    return pSlot->nState;
}

/* 0x14b968 size 36 */
void ContorlItem_SetFocus(ControlObject *pControl, int bFocus)
{
    CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    pSlot->bFocus = (uint8_t)bFocus;
}

/* 0x14b98c size 24 */
int ControlItem_GetFocus(const ControlObject *pControl)
{
    const CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    return pSlot->bFocus;
}

/* 0x14b9a4 size 36 */
void ContorlItem_SetMoving(ControlObject *pControl, int bMoving)
{
    CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    pSlot->bMoving = (uint8_t)bMoving;
}

/* 0x14b9c8 size 28 */
int ControlItem_GetMoving(const ControlObject *pControl)
{
    const CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    return pSlot != NULL ? pSlot->bMoving : 0;
}

/* 0x14b9e4 size 36 */
void ContorlItem_SetOn(ControlObject *pControl, int bOn)
{
    CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    pSlot->bOn = (uint8_t)bOn;
}

/* 0x14ba08 size 24 */
int ControlItem_GetOn(const ControlObject *pControl)
{
    const CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    return pSlot->bOn;
}

/* 0x14ba20 size 252: the item and a frame in the colour of its rarity */
void ControlItem_Draw(ControlObject *pControl)
{
    const CONTROLITEM *pSlot = ControlObject_GetData(pControl);
    unsigned nFlags;
    UIRECT   rect;
    int      nLoc;

    if (pSlot->pItem == NULL)
        return;
    rect = ControlObject_GetAbsoluteRect(pControl);
    ITEM_DrawPorting(pSlot->pItem, (int)rect.nX, (int)rect.nY, 0, 1);

    nFlags = UIITEM_GetFlags(pSlot->pItem);
    if (nFlags & UIITEM_FLAG_FIRST) {
        nLoc = ITEMFRAME_LOC_FIRST;
    } else if (nFlags & UIITEM_FLAG_SECOND) {
        nLoc = ITEMFRAME_LOC_SECOND;
    } else {
        int nRarity = ITEMSYSTEM_GetRarity(pSlot->pItem);

        if (nRarity < 1 || nRarity > 4)
            return;
        nLoc = ITEMFRAME_LOC_RARITY + nRarity;
    }
    GRPX_DrawPart(IMGSYS_GetGroup(ITEMFRAME_IMAGE), (int)rect.nX, (int)rect.nY,
                  IMGSYS_GetLoc(ITEMFRAME_IMAGE, nLoc), GRPX_ALIGN_LEFT, 1, 0);
}

/* 0x14bb1c size 72: the dragged item, a quarter transparent */
void ControlItem_DrawMovingItem(ControlObject *pControl, int x, int y)
{
    const CONTROLITEM *pSlot = ControlObject_GetData(pControl);

    if (pSlot->pItem != NULL)
        ITEM_DrawPorting(pSlot->pItem, x, y, 25, 0);
}

/* ---- ControlSkill --------------------------------------------------------- */

static int Skill_IsInside(const ControlObject *pControl, const TOUCHPOINT *pPoint)
{
    UIRECT rect = ControlObject_GetAbsoluteRect(pControl);

    return Rect_IncludePointRelative(&rect, pPoint->nX, pPoint->nY);
}

/* 0x14c838 size 4 */
int64_t ControlSkill_EventProc(ControlObject *pControl, int64_t nInput, const void *pParam,
                               void *pParam2)
{
    return TouchHandle_ControlEventProc(pControl, nInput, pParam, pParam2);
}

/* 0x14c83c size 528 */
int64_t ControlSkill_ControlEventProc(ControlObject *pControl, int64_t nEvent,
                                      const TOUCHPOINT *pPoint, void *pParam)
{
    CONTROLSKILL  *pSkill = ControlObject_GetData(pControl);
    ControlObject *pScroll = pSkill->pScroll;

    (void)pParam;
    if (nEvent == CONTROL_EVENT_PRESS && pPoint == NULL)
        return pSkill->fpExecute(pControl);

    switch (nEvent) {
    case CONTROL_EVENT_PRESS:
        if (pScroll != NULL) {
            if (!Skill_IsInside(pControl, pPoint))
                return CONTROL_HANDLED_PASS;
            ControlScroll_EventProcPressed(pScroll, pPoint->nX, pPoint->nY);
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_RELEASE:
        if (pScroll != NULL) {
            if (!Skill_IsInside(pControl, pPoint))
                return CONTROL_HANDLED_PASS;
            ControlScroll_EventProcReleased(pScroll, pPoint->nX, pPoint->nY);
            if (ControlScroll_GetState(pScroll) != CONTROLSCROLL_IDLE)
                return CONTROL_HANDLED;
        }
        pSkill->fpExecute(pControl);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVEEND:
        if (pScroll != NULL)
            ControlScroll_EventProcReleased(pScroll, pPoint->nX, pPoint->nY);
        return CONTROL_HANDLED;
    case CONTROL_EVENT_MOVING:
        if (pScroll != NULL) {
            const TOUCHPOINT *pOffset = TouchHandle_GetControlOffset();

            ControlScroll_EventProcMovePointer(pScroll, pPoint->nX + pOffset->nX,
                                               pPoint->nY + pOffset->nY);
        }
        return CONTROL_HANDLED;
    case CONTROL_EVENT_FOCUS:
        if (pScroll != NULL && !Skill_IsInside(pControl, pPoint))
            return CONTROL_HANDLED_PASS;
        pSkill->bFocus = 1;
        return CONTROL_HANDLED;
    case CONTROL_EVENT_UNFOCUS:
        pSkill->bFocus = 0;
        return CONTROL_HANDLED;
    default:
        return CONTROL_NOT_HANDLED;
    }
}

/* 0x14ca4c size 24 */
CONTROL_EXECUTEPROC ControlSkill_GetExecuteProc(const ControlObject *pControl)
{
    const CONTROLSKILL *pSkill = ControlObject_GetData(pControl);

    return pSkill->fpExecute;
}

/* 0x14ca64 size 276 */
ControlObject *ControlSkill_Create(ControlObject *pParent, int64_t x, int64_t y,
                                   CONTROL_EXECUTEPROC fpExecute)
{
    ControlObject *pControl =
        ControlObject_AddControlObject(pParent, 0, 0, 3, ControlSkill_EventProc);
    CONTROLSKILL *pSkill;

    ControlObject_SetControlProc(pControl, ControlSkill_ControlEventProc);
    ControlObject_SetDeleteProc(pControl, ControlSkill_Delete);
    ControlObject_SetUserType(pControl, CONTROL_USERTYPE_SKILL);
    ControlObject_SetRect(pControl, x, y, CONTROLSKILL_SIZE, CONTROLSKILL_SIZE);
    ControlObject_SetControlEventCallType(pControl, CONTROL_CALL_ON_RELEASE);
    TouchHandle_UnuseControlEventOn(pControl);
    TouchHandle_UnuseControlEventMovePointer(pControl);

    pSkill = MEM_Malloc(sizeof(*pSkill));
    ControlObject_SetData(pControl, pSkill);
    memset(pSkill, 0, sizeof(*pSkill));
    pSkill->pSkillInfo = MEM_Malloc(sizeof(*pSkill->pSkillInfo));
    /* PORT: left unset by the original until the screen fills it */
    memset(pSkill->pSkillInfo, 0, sizeof(*pSkill->pSkillInfo));
    pSkill->fpExecute = fpExecute;
    return pControl;
}

/* 0x14cb78 size 56 */
int ControlSkill_Delete(ControlObject *pControl)
{
    if (pControl != NULL) {
        CONTROLSKILL *pSkill = ControlObject_GetData(pControl);

        MEM_Free(pSkill->pSkillInfo);
        MEM_Free(pSkill);
    }
    return 1;
}

/* 0x14cbb0 size 28 */
SKILLINFO *ControlSkill_GetSkillInfo(const ControlObject *pControl)
{
    const CONTROLSKILL *pSkill;

    if (pControl == NULL)
        return NULL;
    pSkill = ControlObject_GetData(pControl);
    return pSkill->pSkillInfo;
}

/* 0x14cbcc size 24 */
CONTROL_DRAWPROC ControlSkill_GetDrawProc(const ControlObject *pControl)
{
    const CONTROLSKILL *pSkill = ControlObject_GetData(pControl);

    return pSkill->fpDraw;
}

/* 0x14cbe4 size 36 */
void ControlSkill_SetDrawProc(ControlObject *pControl, CONTROL_DRAWPROC fpDraw)
{
    CONTROLSKILL *pSkill = ControlObject_GetData(pControl);

    pSkill->fpDraw = fpDraw;
}

/* 0x14cc08 size 36 */
void ContorlSkill_SetState(ControlObject *pControl, int nState)
{
    CONTROLSKILL *pSkill = ControlObject_GetData(pControl);

    pSkill->nState = (uint8_t)nState;
}

/* 0x14cc2c size 24 */
int ControlSkill_GetState(const ControlObject *pControl)
{
    const CONTROLSKILL *pSkill = ControlObject_GetData(pControl);

    return pSkill->nState;
}

/* 0x14cc44 size 36 */
void ControlSkill_SetScrollControl(ControlObject *pControl, ControlObject *pScroll)
{
    CONTROLSKILL *pSkill = ControlObject_GetData(pControl);

    pSkill->pScroll = pScroll;
}

/* 0x14cc68 size 80 */
void ControlSkill_Draw(ControlObject *pControl)
{
    const CONTROLSKILL *pSkill;

    if (pControl == NULL || ControlObject_GetShow(pControl) == CONTROL_SHOW_OFF)
        return;
    pSkill = ControlObject_GetData(pControl);
    if (pSkill != NULL && pSkill->fpDraw != NULL)
        pSkill->fpDraw(pControl);
}

/* 0x14ccb8 size 4: empty in the original */
void ControlSkill_DrawMovingIcon(ControlObject *pControl)
{
    (void)pControl;
}
