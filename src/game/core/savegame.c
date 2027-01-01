/* savegame.c - SAVE_*: what the blocks of a slot file hold (save.c has the file
 * itself), the slot list, and saving and loading the running game. All values
 * are little-endian. */
#include "game/core/save.h"

#include <string.h>

#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/fairy.h"
#include "game/char/herolook.h"
#include "game/char/mastermode.h"
#include "game/char/element.h"
#include "game/char/teleport.h"
#include "game/event/trial.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/file.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/draw/map_draw.h"
#include "game/item/item.h"
#include "game/menu/menu_extern.h"
#include "game/sys/achievements.h"
#include "game/sys/heroname.h"
#include "game/sys/key.h"
#include "game/sys/securevar.h"
#include "platform/cs/cs.h"

#define ITEM_DATA_SIZE 18            /* a saved item without options */
#define SKILLGRADE_COUNT 16
#define SAVE_BUILD_EVENT_SHIFT 0x4e4d /* older builds had one event less */
#define SAVE_BUILD_SLOT_EXPERIENCE 0x29c4

/* ---- items -------------------------------------------------------------------- */

/* 0x1dd26c size 236: u8 size of the rest (0: no item), then u64 uid, u16 info,
 * u32 value, u8 magic rate, u8 sockets, u16 enchant, and u16 info, i16 value for
 * each option */
int SAVE_SaveItem(uint8_t *p, const struct ITEM *pItem)
{
    uint8_t *q = p + 1;
    const ITEMOPT *pOption;

    if (pItem != NULL) {
        MEM_WriteUint64_S(&q, pItem->nUID);
        MEM_WriteUint16_S(&q, pItem->nInfo);
        MEM_WriteUint32_S(&q, (uint32_t)pItem->nValue);
        MEM_WriteUint8_S(&q, pItem->nMagicRate);
        MEM_WriteUint8_S(&q, pItem->nSocket);
        MEM_WriteUint16_S(&q, pItem->nEnchant);
        for (pOption = pItem->pOption; pOption != NULL; pOption = pOption->pNext) {
            MEM_WriteUint16_S(&q, pOption->nInfo);
            MEM_WriteInt16_S(&q, pOption->nValue);
        }
    }
    MEM_WriteUint8(p, (uint8_t)(q - p - 1));
    return (int)(q - p) & 0xff;
}

/* 0x1dd9b4 size 400: pnSize may be NULL */
int SAVE_LoadItem(const uint8_t *p, struct ITEM **ppItem, int *pnSize)
{
    const int nSize = MEM_ReadUint8_S(&p);
    ITEM *pItem = NULL;
    int nOption;

    if (nSize != 0) {
        pItem = ITEMPOOL_Allocate();
        if (pItem == NULL)
            return 0;
        pItem->nUID = MEM_ReadUint64_S(&p);
        pItem->nInfo = MEM_ReadUint16_S(&p);
        pItem->nValue = MEM_ReadUint32_S(&p);
        pItem->nMagicRate = MEM_ReadUint8_S(&p);
        pItem->nSocket = MEM_ReadUint8_S(&p);
        pItem->nEnchant = MEM_ReadUint16_S(&p);
        for (nOption = (nSize - ITEM_DATA_SIZE) / 4; nOption > 0; nOption--) {
            const int nInfo = MEM_ReadUint16_S(&p);
            const int nValue = MEM_ReadInt16_S(&p);

            if (!ITEM_AddOptionEx(pItem, UTIL_GetBitValue(nInfo, 15, 13), UTIL_GetBitValue(nInfo, 6, 0),
                                  nValue)) {
                ITEMPOOL_Free(pItem);
                return 0;
            }
        }
    }
    /* PORT: one of the things that did not stack when the game was saved */
    if (pItem != NULL && ITEM_GetID(pItem) < ITEMDATABASE_nRecordCount &&
        ITEMDATABASE_IsStack(ITEM_GetID(pItem)) && ITEM_GetCount(pItem) == 0)
        ITEM_SetCount(pItem, 1);
    *ppItem = pItem;
    if (pnSize != NULL)
        *pnSize = nSize + 1;
    return 1;
}

/* ---- characters ------------------------------------------------------------------ */

/* 0x1dccd4 size 1432 */
int SAVE_SaveCharacter(uint8_t *p, struct CHAR *pChar)
{
    uint8_t *q = p;
    uint8_t *pCount;
    const char *szName;
    const ACT *pAct;
    int i, nCount;

    if (pChar == NULL)
        return 0;
    MEM_WriteUint8_S(&q, pChar->nLevel);
    MEM_WriteUint8_S(&q, (uint8_t)pChar->nClass);
    MEM_WriteUint8_S(&q, (uint8_t)pChar->nType);
    MEM_WriteUint16_S(&q, pChar->nID);
    szName = CHAR_GetName(pChar);
    MEM_WriteUint8_S(&q, (uint8_t)strlen(szName));
    MEM_Write_S(&q, szName, (int)strlen(szName));
    MEM_WriteUint8_S(&q, pChar->nState);
    MEM_WriteUint16_S(&q, (uint16_t)CHAR_GetStatusPoint(pChar));
    for (i = 0; i < CHAR_STAT_COUNT; i++) {
        MEM_WriteUint8_S(&q, (uint8_t)CHAR_GetStatBase(pChar, i));
        MEM_WriteUint16_S(&q, (uint16_t)CHAR_GetStatMain(pChar, i));
        MEM_WriteUint8_S(&q, (uint8_t)CHAR_GetStatBonus(pChar, i));
    }
    MEM_WriteUint32_S(&q, (uint32_t)CHAR_GetExperience(pChar));
    MEM_WriteUint32_S(&q, (uint32_t)pChar->nLife);
    MEM_WriteUint32_S(&q, (uint32_t)pChar->nMana);
    for (i = 0; i < CHAR_EQUIP_COUNT; i++)
        q += SAVE_SaveItem(q, CHAR_GetEquipItem(pChar, i));
    MEM_WriteUint8_S(&q, (uint8_t)CHAR_GetSkillPoint(pChar));
    pCount = q++;
    nCount = 0;
    for (pAct = pChar->pActList; pAct != NULL; pAct = pAct->pNext) {
        MEM_WriteUint8_S(&q, (uint8_t)pAct->nID);
        MEM_WriteUint8_S(&q, pAct->nLevel);
        MEM_WriteUint8_S(&q, pAct->nUsage);
        nCount++;
    }
    MEM_WriteUint8(pCount, (uint8_t)nCount);
    MEM_WriteUint8_S(&q, pChar->ai.nUsage);
    MEM_WriteUint8_S(&q, pChar->ai.nUsage);
    MEM_WriteUint16_S(&q, pChar->nSkillOpen);
    for (i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        MEM_WriteUint8_S(&q, (uint8_t)CHAR_GetShortcutType(pChar, i));
        MEM_WriteUint16_S(&q, (uint16_t)CHAR_GetShortcutID(pChar, i));
    }
    MEM_WriteUint8_S(&q, pChar->nDisplayFlags);
    for (i = 0; i < SKILLGRADE_COUNT; i++)
        MEM_WriteUint8_S(&q, pChar->aSkillGrade[i]);
    return (int)(q - p);
}

/* 0x1dd358 size 1628: pChar comes fresh from CHARSYSTEM_Allocate */
int SAVE_LoadCharacter(const uint8_t *p, struct CHAR *pChar)
{
    const int bMain = PLAYER_pMainPlayer != NULL && PLAYER_pMainPlayer == pChar;
    char szName[256];
    int i, nSize, nCount;

    pChar->nLevel = MEM_ReadUint8_S(&p);
    pChar->nClass = MEM_ReadInt8_S(&p);
    pChar->nType = MEM_ReadInt8_S(&p);
    pChar->nID = MEM_ReadUint16_S(&p);
    nCount = MEM_ReadUint8_S(&p);
    if (nCount != 0) {
        memset(szName, 0, sizeof szName);
        MEM_Read_S(szName, &p, nCount);
        CHAR_SetName(pChar, szName);
    }
    CHAR_SetSituation(pChar, MEM_ReadUint8_S(&p));
    CHAR_SetStatusPoint(pChar, MEM_ReadUint16_S(&p));
    if (bMain)
        SV_TStatPointSet(CHAR_GetStatusPoint(pChar));
    for (i = 0; i < CHAR_STAT_COUNT; i++) {
        CHAR_SetStatBase(pChar, i, MEM_ReadUint8_S(&p));
        CHAR_SetStatMain(pChar, i, MEM_ReadUint16_S(&p));
        CHAR_SetStatBonus(pChar, i, MEM_ReadUint8_S(&p));
    }
    CHAR_SetExperience(pChar, (int)MEM_ReadUint32_S(&p));
    pChar->nLife = (int32_t)MEM_ReadUint32_S(&p);
    pChar->nMana = (int32_t)MEM_ReadUint32_S(&p);
    for (i = 0; i < CHAR_EQUIP_COUNT; i++) {
        if (!SAVE_LoadItem(p, &pChar->pEquip[i], &nSize))
            return 0;
        p += nSize;
    }
    CHAR_SetSkillPoint(pChar, MEM_ReadUint8_S(&p));
    if (bMain)
        SV_TSkillPointSet(CHAR_GetSkillPoint(pChar));
    for (nCount = MEM_ReadUint8_S(&p); nCount > 0; nCount--) {
        const int nActID = MEM_ReadUint8_S(&p);
        const int nLevel = MEM_ReadUint8_S(&p);
        const uint8_t nByte7 = MEM_ReadUint8_S(&p);
        ACT *pAct;

        if (CHAR_LearnAction(pChar, nActID, nLevel) == NULL)
            return 0;
        pAct = CHAR_FindAction(pChar, nActID);
        if (pAct != NULL)
            pAct->nUsage = nByte7;
    }
    pChar->ai.nUsage = MEM_ReadUint8_S(&p);
    pChar->ai.nUsage = MEM_ReadUint8_S(&p);
    pChar->nSkillOpen = MEM_ReadUint16_S(&p);
    for (i = 0; i < CHAR_SHORTCUT_COUNT; i++) {
        CHAR_SetShortcutType(pChar, i, MEM_ReadUint8_S(&p));
        CHAR_SetShortcutID(pChar, i, MEM_ReadUint16_S(&p));
    }
    pChar->nDisplayFlags = MEM_ReadUint8_S(&p);
    for (i = 0; i < SKILLGRADE_COUNT; i++)
        pChar->aSkillGrade[i] = MEM_ReadUint8_S(&p);
    pChar->nTeam = CHAR_TEAM_PARTY;
    CHAR_SetDefaultInfo(pChar);
    MONSTERAI_Init(pChar);
    return 1;
}

/* 0x1de834 size 240 */
struct CHAR *SAVE_LoadCharacterDirectEx(const uint8_t *pData, int nSlot, int bExperience)
{
    const uint8_t *pBlock;
    unsigned nSize;
    MERCENARYSLOT *pSlot;
    CHAR *pChar;

    if (!SAVE_LoadCharacterInfoBlock(pData, (unsigned)nSlot, &pBlock, &nSize) || nSize == 0)
        return NULL;
    pChar = CHARSYSTEM_Allocate();
    if (pChar == NULL)
        return NULL;
    if (!SAVE_LoadCharacter(pBlock, pChar)) {
        CHARSYSTEM_Free(pChar); /* PORT: the original loses it */
        return NULL;
    }
    if (bExperience) {
        pSlot = &MERCENARYSYSTEM_pSlotList[nSlot];
        if ((pSlot->nFlags & MERCENARYSLOT_USED) && pSlot->nExperience > 0) {
            CHAR_AddExperience(pChar, pSlot->nExperience, 0);
            pSlot->nExperience = 0;
        }
    }
    if (nSlot != 0)
        MERCENARYSYSTEM_UpdateSkillLevel(pChar, pChar->nLevel);
    return pChar;
}

/* 0x1de9ac size 176: from the pool, else from the file */
struct CHAR *SAVE_LoadCharacterEx(int nSaveSlot, int nMercenarySlot)
{
    CHAR *pChar = CHARSYSTEM_FindAsMercenarySlot(nMercenarySlot);
    uint8_t *pData;
    int nSize;

    if (pChar != NULL)
        return pChar;
    if (!SAVE_LoadData(nSaveSlot, &pData, &nSize))
        return NULL;
    pChar = SAVE_LoadCharacterDirectEx(pData, nMercenarySlot, 1);
    MEM_Free(pData);
    if (pChar != NULL)
        pChar->nMercenarySlot = (int8_t)nMercenarySlot;
    return pChar;
}

/* 0x1de924 size 136: from the file, even when it is in the pool */
struct CHAR *SAVE_LoadCharacterDirect(int nSaveSlot, int nMercenarySlot)
{
    CHAR *pChar;
    uint8_t *pData;
    int nSize;

    if (!SAVE_LoadData(nSaveSlot, &pData, &nSize))
        return NULL;
    pChar = SAVE_LoadCharacterDirectEx(pData, nMercenarySlot, 1);
    MEM_Free(pData);
    return pChar;
}

/* 0x1db2cc size 468: u8 count, {u16 offset, u16 size} for each mercenary slot,
 * then the characters. Those that are not in the pool are copied from the file
 * that is about to be replaced. */
int SAVE_SaveCharacterAll(uint8_t *p)
{
    const int nCount = MERCENARYSYSTEM_nSlotCount;
    uint8_t *pOld = NULL;
    int nOldSize = 0;
    int nTotal = nCount * 4 + 1;
    int i;

    if (!SAVE_LoadData(GAMEINFO_nActiveSlot, &pOld, &nOldSize)) {
        pOld = NULL;
        nOldSize = 0;
    }
    MEM_WriteUint8(p, (uint8_t)nCount);
    for (i = 0; i < nCount; i++) {
        uint8_t *pBlock = p + nTotal;
        CHAR *pChar = CHARSYSTEM_FindAsMercenarySlot(i);
        const uint8_t *pOldBlock = NULL;
        unsigned nOldBlock = 0;
        int nSize = 0;

        if (pChar != NULL) {
            nSize = SAVE_SaveCharacter(pBlock, pChar);
        } else if (MERCENARYSYSTEM_pSlotList[i].nFlags & MERCENARYSLOT_USED) {
            if (pOld == NULL)
                return -1;
            if (SAVE_LoadCharacterInfoBlock(pOld, (unsigned)i, &pOldBlock, &nOldBlock)) {
                if (pOldBlock < pOld || pOldBlock - pOld + (int64_t)nOldBlock > nOldSize) {
                    MEM_Free(pOld);
                    return -1;
                }
                memcpy(pBlock, pOldBlock, nOldBlock);
                nSize = (int)nOldBlock;
            }
        }
        SAVE_SetCharacterBlockInfo(p, i, pBlock, nSize);
        nTotal += nSize;
    }
    if (pOld != NULL)
        MEM_Free(pOld);
    return nTotal;
}

/* ---- player ---------------------------------------------------------------------- */

/* 0x1dc9ac size 460 */
int SAVE_SaveMercenarySlot(uint8_t *p)
{
    uint8_t *q = p;
    int i;

    MEM_WriteInt8_S(&q, MERCENARYSYSTEM_nSlotCount);
    for (i = 0; i < MERCENARYSYSTEM_nSlotCount; i++) {
        MERCENARYSLOT *pSlot = &MERCENARYSYSTEM_pSlotList[i];
        int nX = pSlot->nX, nY = pSlot->nY, nDirection = pSlot->nDirection;

        MEM_WriteUint8_S(&q, pSlot->nType);
        MEM_WriteUint8_S(&q, pSlot->nClass);
        MEM_WriteUint16_S(&q, pSlot->nID);
        /* As in the original, the map is written before it is brought up to date
         * below; for the party SAVE_LoadPlayer takes the map of the player
         * block. */
        MEM_WriteInt16_S(&q, pSlot->nMapID);
        if (!MAP_IsNoSave(MAP_nID) && (pSlot->nFlags & MERCENARYSLOT_USED)) {
            CHAR *pChar = CHARSYSTEM_Find(pSlot->nType, pSlot->nID);

            if (pChar != NULL && CHAR_GetPartyIndex(pChar) != -1 && pChar->nState != CHAR_STATE_DEAD) {
                pSlot->nMapID = (int16_t)MAP_nID;
                pSlot->nX = pChar->nX;
                pSlot->nY = pChar->nY;
                pSlot->nDirection = pChar->nDirection;
                nX = pSlot->nX;
                nY = pSlot->nY;
                nDirection = pSlot->nDirection;
            }
        }
        MEM_WriteInt16_S(&q, (int16_t)nX);
        MEM_WriteInt16_S(&q, (int16_t)nY);
        MEM_WriteUint8_S(&q, (uint8_t)nDirection);
        MEM_WriteUint8_S(&q, pSlot->nFlags);
        MEM_WriteUint32_S(&q, (uint32_t)pSlot->nExperience);
        MEM_WriteInt16_S(&q, pSlot->nGroupSkill1);
        MEM_WriteInt16_S(&q, pSlot->nGroupSkill2);
    }
    return (int)(q - p);
}

/* 0x1dcb78 size 348 */
int SAVE_LoadMercenarySlot(const uint8_t *p)
{
    int nCount = MEM_ReadInt8_S(&p);
    int i;

    if (nCount > MERCENARYSYSTEM_nSlotCount)
        nCount = MERCENARYSYSTEM_nSlotCount;
    for (i = 0; i < nCount; i++) {
        MERCENARYSLOT *pSlot = &MERCENARYSYSTEM_pSlotList[i];

        pSlot->nType = MEM_ReadUint8_S(&p);
        pSlot->nClass = MEM_ReadUint8_S(&p);
        pSlot->nID = MEM_ReadUint16_S(&p);
        pSlot->nMapID = MEM_ReadInt16_S(&p);
        pSlot->nX = MEM_ReadInt16_S(&p);
        pSlot->nY = MEM_ReadInt16_S(&p);
        pSlot->nDirection = MEM_ReadUint8_S(&p);
        pSlot->nFlags = MEM_ReadUint8_S(&p);
        pSlot->nExperience = 0;
        if (SAVE_nBuildNumber >= SAVE_BUILD_SLOT_EXPERIENCE)
            pSlot->nExperience = (int32_t)MEM_ReadUint32_S(&p);
        pSlot->nGroupSkill1 = MEM_ReadInt16_S(&p);
        pSlot->nGroupSkill2 = MEM_ReadInt16_S(&p);
    }
    MERCENARYSYSTEM_OpenAll(); /* PORT: offline */
    return 1;
}

/* 0x1db184 size 328 */
int SAVE_SavePlayer(uint8_t *p)
{
    uint8_t *q = p;
    int i;

    if (!MAP_IsNoSave(MAP_nID))
        SAVE_nMapID = (uint16_t)MAP_nID;
    MEM_WriteInt16_S(&q, (int16_t)SAVE_nMapID);
    MEM_WriteInt8_S(&q, CHARSYSTEM_nHeroMercenarySlot);
    for (i = 0; i < PARTY_MAX; i++) {
        const CHAR *pChar = PARTY_GetMember(i);

        MEM_WriteInt8_S(&q, (int8_t)(pChar == NULL ? -1 : pChar->nMercenarySlot));
    }
    MEM_WriteInt8_S(&q, PLAYER_pMainPlayer->nMercenarySlot);
    MEM_WriteInt8_S(&q, PLAYER_pActivePlayer->nMercenarySlot);
    return (int)(q - p) + SAVE_SaveMercenarySlot(q);
}

/* 0x1dbdb0 size 260 */
int SAVE_LoadPlayer(const uint8_t *p)
{
    int i;

    SAVE_nMapID = (uint16_t)MEM_ReadInt16_S(&p);
    SAVE_nHeroMercenarySlot = MEM_ReadInt8_S(&p);
    for (i = 0; i < PARTY_MAX; i++)
        SAVE_nPartyMercenarySlot[i] = MEM_ReadInt8_S(&p);
    SAVE_nMainMercenarySlot = MEM_ReadInt8_S(&p);
    SAVE_nActiveMercenarySlot = MEM_ReadInt8_S(&p);
    SAVE_LoadMercenarySlot(p);
    if ((int16_t)SAVE_nMapID < 0 && SAVE_nActiveMercenarySlot >= 0) /* PORT: second check */
        SAVE_nMapID = (uint16_t)MERCENARYSYSTEM_pSlotList[SAVE_nActiveMercenarySlot].nMapID;
    return 1;
}

/* ---- inventory ---------------------------------------------------------------------- */

/* 0x1db4a0 size 264 */
int SAVE_SaveInventory(uint8_t *p)
{
    uint8_t *q = p;
    int nBag, i, nSlots;

    MEM_WriteUint32_S(&q, (uint32_t)INVEN_GetMoney());
    for (nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        const ITEM *pBag = INVEN_pBagSlot[nBag];

        q += SAVE_SaveItem(q, pBag);
        nSlots = pBag == NULL ? 0 : ITEM_GetBagSlotCount(pBag);
        for (i = 0; i < nSlots; i++)
            q += SAVE_SaveItem(q, INVEN_pItem[nBag][i]);
    }
    return (int)(q - p);
}

/* 0x1dbeb4 size 304 */
int SAVE_LoadInventory(const uint8_t *p)
{
    int nBag, i, nSlots, nSize;
    ITEM *pItem;

    INVEN_nMoney = MEM_ReadUint32_S(&p);
    SV_GoldSet(INVEN_nMoney);
    for (nBag = 0; nBag < INVEN_BAG_COUNT; nBag++) {
        if (!SAVE_LoadItem(p, &pItem, &nSize))
            return 0;
        p += nSize;
        INVEN_pBagSlot[nBag] = pItem;
        nSlots = pItem == NULL ? 0 : ITEM_GetBagSlotCount(pItem);
        if (nSlots > INVEN_SLOT_COUNT) /* PORT: check */
            return 0;
        for (i = 0; i < nSlots; i++) {
            if (!SAVE_LoadItem(p, &INVEN_pItem[nBag][i], &nSize))
                return 0;
            p += nSize;
        }
    }
    return 1;
}

/* ---- quests, events, the rest ---------------------------------------------------------- */

/* 0x1db5a8 size 412: u16 count, two bits a quest from the top of each byte;
 * u8 count, u16 id and 8 bytes for each quest in progress */
int SAVE_SaveQuest(uint8_t *p)
{
    const int nQuest = QUESTINFOBASE_nRecordCount;
    uint8_t *q = p;
    int i, k;

    MEM_WriteUint16_S(&q, (uint16_t)nQuest);
    for (i = 0; i < nQuest; i += 4) {
        int nBits = 0;

        for (k = 0; k < 4 && i + k < nQuest; k++)
            nBits = UTIL_SetBitValue(nBits, 7 - k * 2, 6 - k * 2, QUESTSYSTEM_pState[i + k]);
        MEM_WriteUint8_S(&q, (uint8_t)nBits);
    }
    MEM_WriteUint8_S(&q, QUESTSYSTEM_nCount);
    for (i = 0; i < QUESTSYSTEM_nCount; i++) {
        MEM_WriteUint16_S(&q, QUESTSYSTEM_pPool[i].nID);
        MEM_Write_S(&q, QUESTSYSTEM_pPool[i].aCount, QUEST_COUNT_MAX);
    }
    return (int)(q - p);
}

/* 0x1dbfe4 size 392 */
int SAVE_LoadQuest(const uint8_t *p)
{
    const int nQuest = MEM_ReadUint16_S(&p);
    int i, k, nCount;

    for (i = 0; i < nQuest; i += 4) {
        const int nBits = MEM_ReadUint8_S(&p);

        for (k = 0; k < 4 && i + k < nQuest; k++)
            if (i + k < QUESTINFOBASE_nRecordCount) /* PORT: check */
                QUESTSYSTEM_pState[i + k] = (uint8_t)UTIL_GetBitValue(nBits, 7 - k * 2, 6 - k * 2);
    }
    nCount = MEM_ReadUint8_S(&p);
    for (i = 0; i < nCount; i++) {
        if (!QUESTSYSTEM_Add(MEM_ReadUint16_S(&p)))
            return 0;
        MEM_Read_S(QUESTSYSTEM_pPool[i].aCount, &p, QUEST_COUNT_MAX);
    }
    return 1;
}

/* 0x1db744 size 392 */
int SAVE_SaveEvent(uint8_t *p)
{
    uint8_t *q = p;
    int i;

    MEM_WriteUint8_S(&q, EVTSYSTEM_nEventStateSize);
    MEM_Write_S(&q, EVTSYSTEM_pEventState, EVTSYSTEM_nEventStateSize);
    /* The count is cut to 8 bits though the pool holds 400; all entries are
     * written. Such a file does not load in the original either. */
    MEM_WriteUint8_S(&q, (uint8_t)CHARLOCSYSTEM_nCount);
    for (i = 0; i < CHARLOCSYSTEM_nCount; i++) {
        const CHARLOC *pLoc = &CHARLOCSYSTEM_pPool[i];

        MEM_WriteUint8_S(&q, pLoc->nType);
        MEM_WriteUint16_S(&q, pLoc->nID);
        MEM_WriteUint16_S(&q, pLoc->nMapID);
        MEM_WriteUint8_S(&q, pLoc->nX);
        MEM_WriteUint8_S(&q, pLoc->nY);
        MEM_WriteUint8_S(&q, pLoc->nDirection);
    }
    MEM_WriteUint8_S(&q, NAMEHIDESYSTEM_nCount);
    for (i = 0; i < NAMEHIDESYSTEM_nCount; i++) {
        MEM_WriteUint8_S(&q, NAMEHIDESYSTEM_pPool[i].nType);
        MEM_WriteUint16_S(&q, NAMEHIDESYSTEM_pPool[i].nID);
    }
    return (int)(q - p);
}

/* 0x1dc16c size 556 */
int SAVE_LoadEvent(const uint8_t *p)
{
    enum { OLD_EVENTS = 0x251, OLD_SIZE = 0x4b, NEW_EVENT = 0x223 };
    int i, nCount, nSize;

    nSize = MEM_ReadUint8_S(&p);
    if (SAVE_nBuildNumber < SAVE_BUILD_EVENT_SHIFT) {
        uint8_t aOld[256] = { 0 }; /* PORT: not OLD_SIZE bytes from the heap */
        int nEvent = 0;

        MEM_Read_S(aOld, &p, nSize);
        for (i = 0; i < OLD_EVENTS; i++) {
            const int bOn = aOld[i >> 3] >> (i & 7) & 1;

            if (i == NEW_EVENT) /* an event split in two */
                EVTSYSTEM_SetEventState(nEvent++, bOn);
            EVTSYSTEM_SetEventState(nEvent++, bOn);
        }
        (void)OLD_SIZE;
    } else {
        const int nRead = nSize < EVTSYSTEM_nEventStateSize ? nSize : EVTSYSTEM_nEventStateSize;

        MEM_Read_S(EVTSYSTEM_pEventState, &p, nRead);
        /* PORT: the original skips backwards when the file has more events */
        MEM_Skip_S(&p, nSize - nRead);
    }
    for (nCount = MEM_ReadUint8_S(&p); nCount > 0; nCount--) {
        const int nType = MEM_ReadUint8_S(&p);
        const int nID = MEM_ReadUint16_S(&p);
        const int nMapID = MEM_ReadUint16_S(&p);
        const int nX = MEM_ReadUint8_S(&p);
        const int nY = MEM_ReadUint8_S(&p);
        const int nDirection = MEM_ReadUint8_S(&p);

        if (!CHARLOCSYSTEM_Add(nType, nID, nMapID, nX, nY, nDirection))
            return 0;
    }
    for (nCount = MEM_ReadUint8_S(&p); nCount > 0; nCount--) {
        const int nType = MEM_ReadUint8_S(&p);
        const int nID = MEM_ReadUint16_S(&p);

        if (!NAMEHIDESYSTEM_Add(nType, nID))
            return 0;
    }
    return 1;
}

/* 0x1db8cc size 224: recipes, map objects that are gone, maps already announced */
int SAVE_SaveETC(uint8_t *p)
{
    const int nRecipe = MIXSYSTEM_GetRecipeBookSize();
    const int nNotice = MAPSYSTEM_GetSaveNoticeSize();
    uint8_t *q = p;

    MEM_WriteUint16_S(&q, (uint16_t)nRecipe);
    MEM_Write_S(&q, MIXSYSTEM_pRecipeBook, nRecipe);
    MEM_WriteUint16_S(&q, MAPTRASHSYSTEM_COUNT);
    MEM_Write_S(&q, MAPTRASHSYSTEM_pTrash, MAPTRASHSYSTEM_COUNT * 8);
    MEM_WriteUint16_S(&q, (uint16_t)nNotice);
    MEM_Write_S(&q, MAPSYSTEM_pSaveNotice, nNotice);
    /* PORT: older versions do not look at the rest. A new kind of data goes to the end, in
     * the form that save_FindExtra expects. */
    q += MASTERMODE_Save(q);
    q += HEROLOOK_Save(q);
    q += HERONAME_Save(q);
    q += FAIRY_Save(q);
    q += BOSSPITY_Save(q);
    q += TELEPORT_Save(q);
    q += ELEMENT_Save(q);
    q += TRIAL_Save(q);
    return (int)(q - p);
}

/* Reads nSize bytes, of which only nMax fit. Name invented. */
static void save_ReadLimited(void *pDst, const uint8_t **pp, int nSize, int nMax)
{
    const int nRead = nSize < nMax ? nSize : nMax;

    MEM_Read_S(pDst, pp, nRead);
    MEM_Skip_S(pp, nSize - nRead);
}

/* PORT: behind the data of the original and of MASTERMODE, blocks of the form
 * { u16 magic, u8 version, u8 size, size bytes }, in any order. p: the data of MASTERMODE,
 * which older files may not have. The whole block, NULL if it is not there. */
#define SAVE_EXTRA_HEADER 4
#define SAVE_EXTRA_NAME   0x4e48 /* "HN", heroname.c */

static const uint8_t *save_FindExtra(const uint8_t *p, int nSize, int nMagic)
{
    int nPos = MASTERMODE_GetSaveSize(p, nSize);

    while (nPos + SAVE_EXTRA_HEADER <= nSize) {
        const int nBlock = SAVE_EXTRA_HEADER + p[nPos + SAVE_EXTRA_HEADER - 1];

        if (nPos + nBlock > nSize)
            break;
        if (MEM_ReadUint16(p + nPos) == nMagic)
            return p + nPos;
        nPos += nBlock;
    }
    return NULL;
}

/* 0x1dc398 size 340 */
int SAVE_LoadETC(const uint8_t *p, int nBlockSize)
{
    const uint8_t *const pBegin = p;
    char szName[HERONAME_SIZE];
    int nSize;

    nSize = MEM_ReadUint16_S(&p);
    save_ReadLimited(MIXSYSTEM_pRecipeBook, &p, nSize, MIXSYSTEM_GetRecipeBookSize());
    nSize = MEM_ReadUint16_S(&p) * 8;
    save_ReadLimited(MAPTRASHSYSTEM_pTrash, &p, nSize, MAPTRASHSYSTEM_COUNT * 8);
    nSize = MEM_ReadUint16_S(&p);
    save_ReadLimited(MAPSYSTEM_pSaveNotice, &p, nSize, MAPSYSTEM_GetSaveNoticeSize());
    nSize = nBlockSize - (int)(p - pBegin); /* PORT */
    MASTERMODE_Load(p, nSize);
    HERONAME_Read(szName, save_FindExtra(p, nSize, SAVE_EXTRA_NAME));
    HERONAME_Set(szName);
    FAIRY_Load(save_FindExtra(p, nSize, FAIRY_SAVE_MAGIC));
    BOSSPITY_Load(save_FindExtra(p, nSize, BOSSPITY_SAVE_MAGIC));
    TELEPORT_Load(save_FindExtra(p, nSize, TELEPORT_SAVE_MAGIC));
    ELEMENT_Load(save_FindExtra(p, nSize, ELEMENT_SAVE_MAGIC), save_FindExtra(p, nSize, ELEMENT_SAVE_MAGIC_OLD));
    TRIAL_Load(save_FindExtra(p, nSize, TRIAL_SAVE_MAGIC));
    HEROLOOK_Load(p, nSize); /* finds its own block */
    return 1;
}

/* ---- the slot list ---------------------------------------------------------------------- */

/* PORT: the mode of a game, the hero's name and look, for the list of the slots */
static void save_ReadExtra(const uint8_t *pData, SAVESLOT *pSlot)
{
    int nBlockSize = SAVE_GetBlockSize(pData, SAVE_BLOCK_ETC);
    const uint8_t *pBegin;
    const uint8_t *p;

    SAVE_LoadBlock(pData, SAVE_BLOCK_ETC, &pBegin);
    p = pBegin;
    MEM_Skip_S(&p, MEM_ReadUint16_S(&p));
    MEM_Skip_S(&p, MEM_ReadUint16_S(&p) * 8);
    MEM_Skip_S(&p, MEM_ReadUint16_S(&p));
    nBlockSize -= (int)(p - pBegin);
    pSlot->bMaster = (uint8_t)MASTERMODE_IsOnInSave(p, nBlockSize);
    HERONAME_Read(pSlot->szHeroName, save_FindExtra(p, nBlockSize, SAVE_EXTRA_NAME));
    HEROLOOK_LoadStyles(p, nBlockSize, pSlot->aHeroStyle);
}

/* 0x1ddb44 size 28 */
void SAVESLOT_Initialize(SAVESLOT *pSlot)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++)
        pSlot->pChar[i] = NULL;
    pSlot->nHero = 0;
    pSlot->bMaster = 0;
    pSlot->szHeroName[0] = '\0';
    memset(pSlot->aHeroStyle, 0, sizeof pSlot->aHeroStyle);
    pSlot->nState = SAVESLOT_ERROR;
}

/* 0x1ddb60 size 108 */
void SAVESLOT_Unload(SAVESLOT *pSlot)
{
    int i;

    /* PORT: also when the state is ERROR; the original loses the characters
     * that were loaded before the error */
    for (i = 0; i < PARTY_MAX; i++)
        if (pSlot->pChar[i] != NULL)
            CHARSYSTEM_Free(pSlot->pChar[i]);
    SAVESLOT_Initialize(pSlot);
}

/* 0x1ddbcc size 180 */
void SAVE_CreateSaveSlot(void)
{
    int i;

    SAVE_RemoveTemporaryFiles();
    for (i = 0; i < SAVE_SLOT_COUNT; i++)
        SAVE_LoadSaveSlot((unsigned)i, &SAVE_pSaveSlot[i]);
}

/* 0x1ddee0 size 340 */
void SAVE_DestroySaveSlot(void)
{
    int i;

    for (i = 0; i < SAVE_SLOT_COUNT; i++)
        SAVESLOT_Unload(&SAVE_pSaveSlot[i]);
}

/* 0x1ddca8 size 216: 1 = every slot is empty or loads */
int SAVE_CheckSaveSlot(void)
{
    int i;

    for (i = 0; i < SAVE_SLOT_COUNT; i++)
        if (!SAVE_LoadSaveSlot((unsigned)i, &SAVE_pSaveSlot[i]))
            return 0;
    return 1;
}

/* 0x1ddca0 size 8, with sub_001de3d8 (size 1116), whose third argument chose the
 * ".tmp" file; the party of the slot is loaded for its portraits */
int SAVE_LoadSaveSlot(unsigned nSlot, SAVESLOT *pSlot)
{
    char szName[128];
    const uint8_t *pBlock;
    uint8_t *pData = NULL;
    CHAR *pHero;
    unsigned nErrorSlot = nSlot;
    int nSize, nError, i;

    if (pSlot == NULL)
        return 0;
    SAVESLOT_Initialize(pSlot);
    if (!SAVE_LoadData((int)nSlot, &pData, &nSize)) {
        SAVE_GetSaveFileName((int)nSlot, szName);
        if (!FILE_IsExist(szName)) {
            pSlot->nState = SAVESLOT_EMPTY;
            pSlot->nError = 0;
            return 1;
        }
        nError = SAVESLOT_ERROR_FILE;
        goto fail;
    }
    SAVE_LoadBlock(pData, SAVE_BLOCK_INFORMATION, &pBlock);
    SAVE_LoadInformation(pBlock);
    if (!SAVE_IsValidInformation(nSlot)) {
        nError = SAVESLOT_ERROR_VERSION;
        nErrorSlot = SAVE_nSlotNumber;
        goto fail;
    }
    SAVE_LoadBlock(pData, SAVE_BLOCK_PLAYER, &pBlock);
    SAVE_LoadPlayer(pBlock);
    if (SAVE_nHeroMercenarySlot < 0) {
        nError = SAVESLOT_ERROR_HERO;
        goto fail;
    }
    /* the hero, to see whether it loads */
    pHero = SAVE_LoadCharacterDirectEx(pData, SAVE_nHeroMercenarySlot, 0);
    if (pHero == NULL) {
        nError = SAVESLOT_ERROR_PARTY;
        goto fail;
    }
    CHARSYSTEM_Free(pHero); /* PORT: stays in the pool in the original */
    for (i = 0; i < PARTY_MAX; i++) {
        if (SAVE_nPartyMercenarySlot[i] < 0)
            continue;
        pSlot->pChar[i] = SAVE_LoadCharacterDirectEx(pData, SAVE_nPartyMercenarySlot[i], 0);
        if (pSlot->pChar[i] == NULL) {
            nError = SAVESLOT_ERROR_PARTY + i;
            goto fail;
        }
        if (SAVE_nPartyMercenarySlot[i] == SAVE_nHeroMercenarySlot)
            pSlot->nHero = (uint8_t)i;
    }
    pSlot->nState = SAVESLOT_USED;
    pSlot->nMapID = SAVE_nMapID;
    save_ReadExtra(pData, pSlot); /* PORT */
    MEM_Free(pData);
    return 1;

fail:
    pSlot->nError = (uint8_t)UTIL_SetBitValue(pSlot->nError, 2, 0, nError);
    pSlot->nError = (uint8_t)UTIL_SetBitValue(pSlot->nError, 5, 3, (int)nErrorSlot);
    if (pData != NULL)
        MEM_Free(pData);
    return 0;
}

/* 0x1ddd80 size 352: 1 = every slot SAVE_UnMerge has written can be played */
int SAVE_CheckRestoredSlots(void)
{
    const uint32_t nMask = SAVE_GetLastRestoredSlotMask();
    int i;

    if (nMask == 0)
        return 0;
    for (i = 0; i < SAVE_SLOT_COUNT; i++)
        if ((nMask >> i & 1) && (!SAVE_LoadSaveSlot((unsigned)i, &SAVE_pSaveSlot[i]) ||
                                 SAVE_pSaveSlot[i].nState != SAVESLOT_USED))
            return 0;
    return 1;
}

/* 0x1de19c size 320: leaves the information of the running game as it was */
int SAVE_IsValidSlotData(unsigned nSlot, const uint8_t *pData, int nSize)
{
    const int64_t nCreateTime = GAMEINFO_nCreateTime;
    const int64_t nConnectCount = GAMEINFO_nConnectCount;
    const uint32_t nVersion = SAVE_nVersion;
    const uint32_t nBuildNumber = SAVE_nBuildNumber;
    const uint8_t nSlotNumber = SAVE_nSlotNumber;
    const uint8_t *pBlock = NULL;
    int bOK;

    if (pData == NULL || nSize < SAVE_DATA_OFFSET)
        return 0;
    SAVE_LoadBlock(pData, SAVE_BLOCK_INFORMATION, &pBlock);
    if (pBlock - pData < SAVE_DATA_OFFSET || pBlock - pData + SAVE_INFORMATION_SIZE > nSize)
        return 0;
    SAVE_LoadInformation(pBlock);
    bOK = SAVE_IsValidInformation(nSlot);
    GAMEINFO_nCreateTime = nCreateTime;
    GAMEINFO_nConnectCount = nConnectCount;
    SAVE_nVersion = nVersion;
    SAVE_nBuildNumber = nBuildNumber;
    SAVE_nSlotNumber = nSlotNumber;
    return bOK;
}

/* ---- saving --------------------------------------------------------------------------------- */

/* 0x1dad1c size 936 */
int SAVE_Save(void)
{
    static int (*const apfnSave[SAVE_BLOCK_COUNT])(uint8_t *p) = {
        SAVE_SaveInformation, SAVE_SavePlayer, SAVE_SaveCharacterAll, SAVE_SaveInventory,
        SAVE_SaveQuest, SAVE_SaveEvent, SAVE_SaveETC
    };
    uint8_t *pData, *p;
    int i, nSize;

    if (!SV_GoldGet(INVEN_nMoney) || !SV_TStatPointGet(CHAR_GetStatusPoint(PLAYER_pMainPlayer)) ||
        !SV_TSkillPointGet(CHAR_GetSkillPoint(PLAYER_pMainPlayer)) ||
        !SV_MainCharacterGet(PLAYER_pMainPlayer)) {
        CS_knlExit(0);
        return 0;
    }
    KEY_ResetActive();
    APPINFO_nEtcInfo = (uint8_t)UTIL_SetBitValue(APPINFO_nEtcInfo, 7, 5, GAMEINFO_nActiveSlot);
    APPINFO_SetWipeout(GAMEINFO_nActiveSlot, 0);
    if (!APPINFO_Save() || (pData = SAVE_AllocateMemory()) == NULL) {
        KEY_SetActive();
        return 0;
    }
    /* PORT: the original writes whatever MEM_Malloc left there to the file */
    memset(pData, 0, SAVE_BUFFER_SIZE);
    p = pData + SAVE_DATA_OFFSET;
    for (i = 0; i < SAVE_BLOCK_COUNT; i++) {
        nSize = apfnSave[i](p);
        if (nSize < 0)
            break;
        SAVE_SetBlockInfo(pData + SAVE_TABLE_OFFSET, i, p, nSize);
        p += nSize;
    }
    nSize = (int)(p - pData);
    if (i == SAVE_BLOCK_COUNT && nSize <= SAVE_MAX_DATA_SIZE) {
        SAVE_BackupUnreadableFile(GAMEINFO_nActiveSlot);
        if (SAVE_SaveData(GAMEINFO_nActiveSlot, pData, nSize)) {
            MEM_Free(pData);
            CHARSYSTEM_RemoveAsSave();
            BOSSPITY_OnSave();    /* PORT */
            ACHIEVEMENTS_Check(); /* PORT: also writes what was counted */
            FAIRY_Check();        /* PORT */
            KEY_SetActive();
            return 1;
        }
    }
    MEM_Free(pData);
    KEY_SetActive();
    return 0;
}

/* ---- loading ---------------------------------------------------------------------------------- */

/* The body of SAVE_LoadCharacterAll for one member (name invented) */
static void save_SetMainPlayer(CHAR *pChar)
{
    pChar->nTeam = CHAR_TEAM_PARTY;
    PLAYER_pMainPlayer = pChar;
    CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    SV_MainCharacterSet(pChar);
}

/* 0x1dea5c size 92 returns the end of the pool and counts; only the count is
 * used */
static int SAVE_FindCharacter(int nType, int nID)
{
    int i, nCount = 0;

    for (i = 0; i < CHARSYSTEM_POOL_SIZE; i++) {
        const CHAR *pChar = &CHARSYSTEM_pPool[i];

        if (pChar->nState != CHAR_STATE_FREE && pChar->nType == nType && pChar->nID == nID)
            nCount++;
    }
    return nCount;
}

/* 0x1deab8 size 888: the party of the active slot */
int SAVE_LoadCharacterAll(void)
{
    uint8_t *pData = NULL;
    CHAR *pChar = NULL;
    int nSize, i;
    int bRepaired = 0;

    if (!SAVE_LoadData(GAMEINFO_nActiveSlot, &pData, &nSize))
        return 0;
    for (i = 0; i < PARTY_MAX; i++) {
        const int nSlot = SAVE_nPartyMercenarySlot[i];

        if (nSlot < 0 || nSlot >= MERCENARYSYSTEM_nSlotCount)
            continue;
        pChar = CHARSYSTEM_FindAsMercenarySlot(nSlot);
        if (pChar == NULL)
            pChar = SAVE_LoadCharacterDirectEx(pData, nSlot, 1);
        if (pChar == NULL) {
            MEM_Free(pData);
            return 0;
        }
        if (SAVE_FindCharacter(CHAR_TYPE_PLAYER, 0) < 2) {
            const MERCENARYSLOT *pSlot = &MERCENARYSYSTEM_pSlotList[nSlot];
            const int nState = pChar->nState;

            pChar->nMercenarySlot = (int8_t)nSlot;
            if (SAVE_nHeroMercenarySlot == nSlot)
                CHARSYSTEM_nHeroMercenarySlot = (int8_t)nSlot;
            if (SAVE_nMainMercenarySlot == nSlot) {
                save_SetMainPlayer(pChar);
                T_Mainplayerset();
            }
            PARTY_AddMember(i, pChar);
            if (SAVE_nActiveMercenarySlot == nSlot)
                PLAYER_SetActivePlayer(pChar);
            pChar->nX = pSlot->nX;
            pChar->nY = pSlot->nY;
            CHAR_SetDirection(pChar, pSlot->nDirection);
            if (nState == CHAR_STATE_DEAD)
                CHAR_SetSituation(pChar, CHAR_STATE_DEAD);
        } else { /* a file with two heroes */
            CHARSYSTEM_Remove(pChar);
            pChar = CHARSYSTEM_Find(CHAR_TYPE_PLAYER, 0);
            if (SAVE_nMainMercenarySlot == nSlot)
                save_SetMainPlayer(pChar);
            if (SAVE_nActiveMercenarySlot == nSlot)
                PLAYER_SetActivePlayer(pChar);
            bRepaired = 1;
        }
    }
    MEM_Free(pData);
    if (bRepaired)
        SAVE_Save();

    /* somebody has to be alive */
    for (i = 0; i < PARTY_MAX; i++) {
        pChar = PARTY_GetMember(i);
        if (pChar != NULL && pChar->nState == CHAR_STATE_NORMAL && pChar->nLife > 0)
            break;
    }
    if (i == PARTY_MAX) {
        pChar = PLAYER_pActivePlayer != NULL ? PLAYER_pActivePlayer : PLAYER_pMainPlayer;
        if (pChar == NULL) {
            SAVE_nLiveMercenarySlot = -1;
            return 1;
        }
        CHARSYSTEM_Revive(pChar, pChar->nX, pChar->nY, 10, 0);
    }
    SAVE_nLiveMercenarySlot = pChar->nMercenarySlot;
    return 1;
}

/* 0x1dc4ec size 228: somebody outside the map comes in at one of its links */
void SAVE_ReviseCharacterLocation(struct CHAR *pChar)
{
    if (pChar == NULL || pChar->nState != CHAR_STATE_NORMAL ||
        (pChar->nX > 0 && pChar->nY > 0 && pChar->nX < MAP_nW * 16 && pChar->nY < MAP_nH * 16))
        return;
    if (MAPSYSTEM_nLinkCount == 0) {
        pChar->nX = (int16_t)(MAP_nW * 8);
        pChar->nY = (int16_t)(MAP_nH * 8);
    } else {
        const MAPLINK *pLink = &MAPSYSTEM_pLink[MATH_GetRandom(0, MAPSYSTEM_nLinkCount - 1)];

        pChar->nX = (int16_t)(pLink->nX * 16 + 8);
        pChar->nY = (int16_t)(pLink->nY * 16 + 8);
    }
}

/* 0x1a44b0 size 136: blocked, or no way out of it */
static int MapBlockingcheck(int nX, int nY)
{
    return MAP_IsBlockingByPixel(nX, nY) ||
           (MAP_IsBlockingByPixel(nX, nY + 1) && MAP_IsBlockingByPixel(nX + 1, nY) &&
            MAP_IsBlockingByPixel(nX, nY - 1) && MAP_IsBlockingByPixel(nX - 1, nY));
}

/* 0x1a4320 size 400: the nearest free cell in the eight directions. The
 * original first tests the cell numbers as if they were pixels and may give up
 * at that; PORT: left out, the caller has tested the place already. */
static void CheckCharLocation(int *pnX, int *pnY)
{
    /* the third should be { 1, 0 }: a slip of the original */
    static const int8_t aStep[8][2] = {
        { 0, 1 }, { 1, 1 }, { 0, 1 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 }
    };
    int i;

    for (i = 0; i < 501; i++) {
        const int nX = *pnX + aStep[i & 7][0] * (i / 8 + 1);
        const int nY = *pnY + aStep[i & 7][1] * (i / 8 + 1);

        if (!MapBlockingcheck(nX << 4 | 8, nY << 4 | 8)) {
            *pnX = nX;
            *pnY = nY;
            return;
        }
    }
}

/* 0x1dc830 size 332: puts the whole party there. PORT: the original reads the
 * file again for members that are not in the pool; SAVE_LoadCharacterAll has
 * just put all of them there. */
static void CharSetPosition(int nX, int nY)
{
    int i;

    for (i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = SAVE_nPartyMercenarySlot[i] < 0
                          ? NULL : CHARSYSTEM_FindAsMercenarySlot(SAVE_nPartyMercenarySlot[i]);

        if (pChar != NULL) {
            pChar->nX = (int16_t)nX;
            pChar->nY = (int16_t)nY;
        }
    }
}

/* 0x1dc5d0 size 608 */
int SAVE_Load(void)
{
    CHAR *pChar;
    int nMapID, nX, nY;

    if (!SAVE_LoadFile())
        return 0;
    BOSSPITY_Restore(); /* PORT */
    nMapID = (int16_t)SAVE_nMapID;
    /* PORT: the original does not test it and would use a NULL player */
    if (!SAVE_LoadCharacterAll() || PLAYER_pActivePlayer == NULL)
        return 0;
    MAP_Load(nMapID, 1);
    MAP_LoadDeadMercenary();
    pChar = PLAYER_pActivePlayer;
    SAVE_ReviseCharacterLocation(pChar);
    nX = (pChar->nX - 8) >> 4;
    nY = (pChar->nY - 8) >> 4;
    MAP_bFocusMove = 0;
    if (MapBlockingcheck(pChar->nX, pChar->nY)) {
        CheckCharLocation(&nX, &nY);
        CharSetPosition(nX << 4 | 8, nY << 4 | 8);
    }
    MAP_SetFocus(nX << 4 | 8, nY << 4 | 8);
    PLAYER_MakeShortcut(PLAYER_pActivePlayer);
    CHARSYSTEM_ResetInfoState();
    CHARSYSTEM_LoadResourceAll();
    /* the price of a wipe-out (APPINFO_InitWipeout) that was not saved */
    if (APPINFO_IsWipeout(GAMEINFO_nActiveSlot)) {
        const int nExperience = CHAR_GetExperience(PLAYER_pMainPlayer);

        CHAR_SetExperience(PLAYER_pMainPlayer, nExperience - nExperience / 20);
    }
    APPINFO_nEtcInfo = (uint8_t)UTIL_SetBitValue(APPINFO_nEtcInfo, 7, 5, GAMEINFO_nActiveSlot);
    APPINFO_Save();
    MERCENARYGROUPSKILLSYSTEM_UpdateLearnBit();
    ACHIEVEMENTS_Check(); /* PORT: what was reached before there were achievements */
    FAIRY_Check();        /* PORT */
    return 1;
}
