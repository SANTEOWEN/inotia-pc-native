/* monsystem.c - see monsystem.h. */
#include "game/monster/monsystem.h"
#include "game/char/fairy.h"
#include "game/char/mastermode.h"

#include "game/data/tables.h"
#include "game/sys/cal.h"
#include "game/sys/math.h"

#define EXPRESS_MONEY 14 /* EXPRESSBASE row: level and a dice (name invented) */

/* 0x001d0274 size 4: empty */
void MONSYSTEM_Create(void)
{
}

/* 0x001d0278 size 4: empty */
void MONSYSTEM_Destroy(void)
{
}

/* 0x001d027c size 160 */
int MONSYSTEM_GetMoney(CHAR *pChar)
{
    int aParam[2];
    int nMoney;

    aParam[0] = pChar->nLevel;
    aParam[1] = MATH_GetRandom(50, 100);
    nMoney = CAL_CalculateExpress(EXPRESS_MONEY, aParam, 2) * MONSYSTEM_MONEY_RATE / 100; /* PORT */
    return FAIRY_GetMoney(MASTERMODE_GetMoney(pChar, nMoney > 1 ? nMoney : 1)); /* PORT: Master Mode, the gold fairy */
}

/* 0x001d031c size 200 */
int MONSYSTEM_GetQuestItemDropRate(int nMonster, int nItemID)
{
    for (int i = 0; i < QUESTDROPBASE_nRecordCount; i++) {
        const QUESTDROPBASE_Record *pDrop = QUESTDROPBASE_GET(i);

        if (pDrop->nMonsterID == nMonster && pDrop->nItemID == nItemID) {
            return pDrop->nRate;
        }
    }
    return 0;
}

/* 0x001d03e4 size 8 */
int MONSYSTEM_SummonBoss(void)
{
    return 0;
}
