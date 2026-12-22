/* statusdice.c - STATUSDICE: rolls the base stats of a character. */
#include "game/char/char_extern.h"
#include "game/char/player.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "game/data/tables.h"
#include "game/ui/popup.h"

uint8_t STATUSDICE_nType;
int8_t  STATUSDICE_nInfo;
int8_t  STATUSDICE_nStatus[CHAR_STAT_COUNT];

/* The dice of a class as dice count * 100 + sides. The columns are not in the
 * order of CHARCLASSBASE. (name invented) */
static int STATUSDICE_GetDice(int nRow, int nClass)
{
    static const uint8_t anColumn[CHAR_CLASS_COUNT] = { 0, 1, 4, 3, 2, 5 };

    return (int)STATUSDICEBASE_GET(nRow)->nDice[anColumn[nClass]];
}

/* 0x001edcf0 size 40 : the dice item of a type */
int STATUSDICE_GetItemID(void)
{
    return STATUSDICE_nType >= 1 && STATUSDICE_nType <= 4 ? 0x34 + STATUSDICE_nType : 0x34;
}

/* 0x001edd18 size 184 */
void STATUSDICE_Apply(CHAR *pChar)
{
    int nText = 12;

    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        CHAR_SetStatBase(pChar, i, STATUSDICE_nStatus[i]);
    }
    if (SAVE_Save()) {
        nText = 42;
        STATUSDICE_nInfo &= ~1;
    }
    UnlockAchievement("CgkI18jg34wPEAIQHQ");
    UIPopupMsg_CreateOKFromTextData(nText, 0, 0, 0);
}

/* 0x001eddd0 size 352 : types 0 to 3 add as many dice, type 4 has rows of its own */
int STATUSDICE_Roll(int nClass, int nType)
{
    int nFirst = nType == 4 ? 6 : 0;

    if ((nType & 0xff) >= 5 || nClass < 0 || nClass >= CHAR_CLASS_COUNT) {
        return 0;
    }
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        int nDice = STATUSDICE_GetDice(nFirst + i, nClass);
        int nCount = nDice / 100 % 100;

        if (nType != 4) {
            nCount += nType;
        }
        if (nCount < 1 || nDice % 100 < 1) {
            return 0;
        }
        STATUSDICE_nStatus[i] = (int8_t)UTIL_PlayDiceEx(1, nCount, nDice % 100);
    }
    return 1;
}

/* 0x001edf30 size 392 : for the levels 1, 26, 51 and 76 */
int STATUSDICE_RollRevision(int nClass, int nLevel, int bSpecial)
{
    int nFirst = bSpecial ? 0x18 : 0x12;

    if (nLevel % 25 != 1) {
        return 0;
    }
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        int nDice = nClass >= 0 && nClass < CHAR_CLASS_COUNT ? STATUSDICE_GetDice(nFirst + i, nClass) : 0;

        STATUSDICE_nStatus[i] = (int8_t)(nDice % 100);
    }
    return 1;
}

/* 0x001ee0b8 size 352 : one die more for each 25 levels */
int STATUSDICE_RollForMercenary(int nClass, int nLevel, int bSpecial)
{
    int nFirst = bSpecial ? 12 : 0;

    if (nClass < 0 || nClass >= CHAR_CLASS_COUNT) {
        return 0;
    }
    for (int i = 0; i < CHAR_STAT_COUNT; i++) {
        int nDice = STATUSDICE_GetDice(nFirst + i, nClass);
        int nCount = nDice / 100 % 100 + (nLevel - 1) / 25;

        if (nCount < 1 || nDice % 100 < 1) {
            return 0;
        }
        STATUSDICE_nStatus[i] = (int8_t)UTIL_PlayDiceEx(1, nCount, nDice % 100);
    }
    return 1;
}
