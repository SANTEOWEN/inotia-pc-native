/* charboss.c - see charboss.h. */
#include "game/monster/charboss.h"

#include <stddef.h>

#include "game/core/mem.h"
#include "game/draw/effect.h"
#include "game/sgl/grp.h"
#include "game/sys/math.h"

CHARBOSSFILTER fpFilterFuncList[CHARBOSS_FILTER_COUNT]; /* 0x2eacb8 */

/* 0x001a4538 size 52. PORT: the original looks for a free entry beyond the end
 * of a full list before it gives up. */
void CHARBOSS_PushFilter(CHARBOSS_FILTERADD pfnAdd, int nParam, CHARBOSS_FILTERREMOVE pfnRemove)
{
    for (int i = 0; i < CHARBOSS_FILTER_COUNT; i++) {
        CHARBOSSFILTER *pFilter = &fpFilterFuncList[i];

        if (pFilter->pfnAdd == NULL) {
            pFilter->nParam = nParam;
            pFilter->pfnAdd = pfnAdd;
            pFilter->pfnRemove = pfnRemove;
            return;
        }
    }
}

/* 0x001a456c size 40. PORT: with an empty list the original looks on in front of it. */
void CHARBOSS_PopFilter(void)
{
    for (int i = CHARBOSS_FILTER_COUNT - 1; i >= 0; i--) {
        if (fpFilterFuncList[i].pfnAdd != NULL) {
            fpFilterFuncList[i].pfnAdd = NULL;
            fpFilterFuncList[i].pfnRemove = NULL;
            return;
        }
    }
}

/* 0x001a4594 size 68 */
void CHARBOSS_AddFilter(void)
{
    for (int i = 0; i < CHARBOSS_FILTER_COUNT && fpFilterFuncList[i].pfnAdd != NULL; i++) {
        fpFilterFuncList[i].pfnAdd(fpFilterFuncList[i].nParam);
    }
}

/* 0x001a45d8 size 100 : the last one first */
void CHARBOSS_RemoveFilter(void)
{
    for (int i = CHARBOSS_FILTER_COUNT - 1; i >= 0; i--) {
        if (fpFilterFuncList[i].pfnRemove != NULL) {
            fpFilterFuncList[i].pfnRemove();
        }
    }
}

/* 0x001a463c size 8 */
void CHARBOSS_SetGamma(int nPercent)
{
    GRP_SetGamma(nPercent - 100);
}

/* 0x001a4644 size 72 */
void CHARBOSS_AddGammaFilter(const CHARBOSSEVENT *pEvent)
{
    CHARBOSS_PushFilter(CHARBOSS_SetGamma, (int)pEvent->data.nGamma, GRP_RemoveColorTone);
}

/* 0x001a468c size 40 : takes off the last filter, whatever it is */
void CHARBOSS_DeleteGammaFilter(void)
{
    CHARBOSS_PopFilter();
}

/* 0x001a46b4 size 8 */
void CHARBOSS_DeleteHolyBless(CHARBOSSEVENT *pEvent)
{
    MEM_Free(pEvent->data.pCasting);
}

/* 0x001a46bc size 12 : only the dice is left of it */
void CHARBOSS_ActiveHolyBless(void)
{
    MATH_GetRandom(1, 3);
}

/* 0x001a46c8 size 4: empty */
void CHARBOSS_AddEffectHolyBless(ACTTRANS *pTrans)
{
    (void)pTrans;
}

/* 0x001a46cc size 88 */
void CHARBOSS_AddEffectForCasting(CHARBOSSEVENT *pEvent)
{
    CHARBOSSCASTING *pCasting = pEvent->data.pCasting;

    if (pCasting != NULL && pCasting->pChar != NULL && pCasting->pChar->nState != CHAR_STATE_DEAD) {
        EFFECTSYSTEM_AddEffectWithEffectID(pCasting->nEffectID, pCasting->pChar->nX, pCasting->pChar->nY,
                                           0, 0);
    }
    MEM_Free(pCasting);
}
