/* skillreset.c - PORT: gives back the skill points of the hero. CHAR_InitializeSkill, which the
 * original did for gems, sets them to his level: the points of elixirs, springs and skill books
 * were lost, and he had not even his first skill. Here what the skills cost comes back.
 * Mercenaries have no points: they learn by themselves with their level. */
#include <stddef.h>

#include "game/char/act.h"
#include "game/char/char_extern.h"
#include "game/char/char_util.h"
#include "game/char/player.h"
#include "game/char/skillreset.h"
#include "game/data/tables.h"
#include "game/item/act.h"
#include "game/sys/securevar.h"

#define POINT_MAX 255 /* one byte in the save; all skills together cost less */

/* The points in pAct, 0 for what is no skill of the class */
static int skillreset_GetCost(const CHAR *pChar, const ACT *pAct)
{
    const ACTDATABASE_Record *pData = ACTDATABASE_GET(pAct->nID);
    const SKILLTRAINBASE_Record *pTrain;

    if (!(pData->nFlags & ACT_FLAG_SKILL) || pData->nSkillTrain < 0 || pAct->nLevel == 0) {
        return 0;
    }
    pTrain = SKILLTRAINBASE_GET(pData->nSkillTrain);
    if (pTrain->nClass != pChar->nClass || pTrain->nActID != pAct->nID) {
        return 0;
    }
    return SKILLTRAINPOINTBASE_GET(pTrain->nTrainPointStart + pAct->nLevel - 1)->nTotalPoint -
           (pAct->nID == CHARCLASSBASE_GET(pChar->nClass)->nStartAct
                ? SKILLTRAINPOINTBASE_GET(pTrain->nTrainPointStart)->nTotalPoint
                : 0);
}

int SKILLRESET_GetPoints(CHAR *pChar)
{
    int nPoint = 0;

    for (const ACT *pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        nPoint += skillreset_GetCost(pChar, pAct);
    }
    return nPoint;
}

int64_t SKILLRESET_GetPrice(CHAR *pChar)
{
    return (int64_t)SKILLRESET_GetPoints(pChar) * SKILLRESET_POINT_PRICE;
}

/* The menu can be opened in the middle of a skill, or on the way to a target for one */
static void skillreset_StopSkill(CHAR *pChar)
{
    ACT *pStand = CHAR_FindActionSure(pChar, ACT_STAND);

    if (pChar->pNextAction != NULL && (ACTDATABASE_GET(pChar->pNextAction->nID)->nFlags & ACT_FLAG_SKILL)) {
        pChar->pNextAction = pStand;
        pChar->pNextTarget = NULL;
        pChar->bActionPending = 0;
    }
    if (pChar->pAction != NULL && (ACTDATABASE_GET(pChar->pAction->nID)->nFlags & ACT_FLAG_SKILL)) {
        CHAR_SetAction(pChar, pStand, NULL);
    }
}

void SKILLRESET_Do(CHAR *pChar)
{
    const int nStartAct = CHARCLASSBASE_GET(pChar->nClass)->nStartAct;
    const int nPoint = CHAR_GetSkillPoint(pChar) + SKILLRESET_GetPoints(pChar);
    ACT *pPrev = NULL;
    ACT *pAct = pChar->pActList;

    skillreset_StopSkill(pChar);
    while (pAct != NULL) {
        const int nActID = pAct->nID;

        if (skillreset_GetCost(pChar, pAct) == 0) {
            pPrev = pAct;
            pAct = pAct->pNext;
        } else if (nActID == nStartAct) {
            CHAR_LearnAction(pChar, nActID, 1);
            pPrev = pAct;
            pAct = pAct->pNext;
        } else {
            PLAYER_RemoveShortcutAll(pChar, CHAR_SHORTCUT_ACT, nActID);
            pAct = ACTLIST_RemoveNode(&pChar->pActList, pPrev, pAct);
            CHAR_InitializeFromSkill(pChar, nActID); /* what a passive one gave */
        }
    }
    CHAR_SetSkillPoint(pChar, nPoint < POINT_MAX ? nPoint : POINT_MAX);
    if (pChar == PLAYER_pMainPlayer) {
        SV_TSkillPointSet(CHAR_GetSkillPoint(pChar));
    }
    CHAR_UpdateActionInfoAll(pChar);
    CHAR_ResetAttrUpdatedAll(pChar);
}
