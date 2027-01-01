/* test_story_keep.h - INOTIA_TEST_STORY_KEEP: not a test. Plays the story until the party has met Dominique in Mist
 * Village, dresses it for the trials and keeps two saved games in the save directory:
 * slot 1 before the trial, slot 2 with what a weapon of each element takes, some talent points and materials for armour. */

#define KEEP_LEVEL 84
#define KEEP_POTION 8 /* Healing Potion (XL) */

static ITEM *KeepMakeGear(int nItemID, int nRarity)
{
    ITEM *pItem;

    do {
        pItem = ITEMSYSTEM_CreateItem(nItemID);
        CHECK(pItem != NULL);
        ITEM_SetGrade(pItem, ITEMSYSTEM_GenerateGradeOfRarity(nRarity));
        ITEMOPTPOOL_FreeList(pItem->pOption);
        pItem->pOption = NULL;
        ITEMSYSTEM_MakeOptionEx(pItem, nRarity, ITEM_GetData(pItem)->nLevel);
    } while (ELEMENT_FromItem(pItem) >= 0);
    return pItem;
}

/* The best the shops have for this level, blue; nWeapon: this class of weapon */
static void KeepDress(CHAR *pChar, int nWeapon)
{
    for (int nSlot = 1 /* no hats: one wants to see who it is */; nSlot < CHAR_EQUIP_COUNT; nSlot++) {
        int nBest = -1, nBestLevel = -1;

        for (int i = 0; i < ITEMDATABASE_nRecordCount; i++) {
            const ITEMDATABASE_Record *pData = ITEMDATABASE_GET(i);
            const ITEMCLASSBASE_Record *pClass = ITEMCLASSBASE_GET(pData->nItemClass);
            const int nLevel = ITEMSYSTEM_GetEquipLevel(i);

            if (!(pClass->nFlags & ITEMCLASS_EQUIP) || (pData->nClassMask & (ITEMDATA_NODROP | ITEMDATA_NOCHANGE)) ||
                !(pClass->nClassMask >> pChar->nClass & 1) || nLevel > KEEP_LEVEL || nLevel <= nBestLevel ||
                pClass->nEquipSlot != (nSlot == CHAR_EQUIP_RING2 ? CHAR_EQUIP_RING : nSlot))
                continue;
            if (nSlot == CHAR_EQUIP_WEAPON && nWeapon >= 0 && pData->nItemClass != nWeapon)
                continue;
            nBest = i;
            nBestLevel = nLevel;
        }
        if (nSlot == CHAR_EQUIP_OFFHAND && CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON) != NULL &&
            (ITEM_GetClass(CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON))->nFlags & ITEMCLASS_TWOHANDED))
            continue;
        if (nBest >= 0) {
            ITEM *pItem = KeepMakeGear(nBest, 2);

            CHAR_SetEquipItem(pChar, nSlot, pItem);
            printf("  slot %d: %s (level %d)\n", nSlot, ITEMSYSTEM_GetSimpleName(nBest), nBestLevel);
        }
    }
    CHAR_UpdateCostumePieceIndex(pChar);
    CHAR_ResetAttrUpdatedAll(pChar);
}

/* All points go into skills, the first ones first, and into strength (or intelligence) and vitality */
static void KeepTrain(CHAR *pChar, int nStat)
{
    int nPoints = CHAR_GetSkillPoint(pChar), nStats = CHAR_GetStatusPoint(pChar);

    for (int nRound = 0; nRound < 5; nRound++) {
        for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
            const SKILLTRAINBASE_Record *pTrain = SKILLTRAINBASE_GET(i);
            const ACT *pAct = CHAR_FindAction(pChar, pTrain->nActID);
            const int nLevel = pAct != NULL ? pAct->nLevel : 0;
            int nNeed;

            if (pTrain->nClass != pChar->nClass || nLevel >= pTrain->nMaxLevel ||
                pTrain->nNeedLevel + nLevel * pTrain->nLevelStep > pChar->nLevel)
                continue;
            nNeed = SKILLTRAINPOINTBASE_GET(pTrain->nTrainPointStart + nLevel)->nNeedPoint;
            if (nNeed > nPoints || CHAR_LearnAction(pChar, pTrain->nActID, nLevel + 1) == NULL)
                continue;
            nPoints -= nNeed;
        }
    }
    CHAR_SetSkillPoint(pChar, nPoints);
    CHAR_SetStatMain(pChar, nStat, CHAR_GetStatMain(pChar, nStat) + nStats * 2 / 3);
    CHAR_SetStatMain(pChar, CHAR_STAT_VIT, CHAR_GetStatMain(pChar, CHAR_STAT_VIT) + nStats - nStats * 2 / 3);
    CHAR_SetStatusPoint(pChar, 0);
    CHAR_ResetAttrUpdatedAll(pChar);
}

static void KeepGive(int nItemID, int nCount)
{
    ITEM *pItem;

    if (nItemID < 0 || (pItem = ITEMSYSTEM_CreatePerfectItem(nItemID)) == NULL) {
        CHECK(0);
        return;
    }
    if (ITEMDATABASE_IsStack(nItemID))
        ITEM_SetCount(pItem, nCount);
    CHECK(INVEN_SaveItem(pItem));
}

static void KeepSave(int nSlot)
{
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_GetMember(i);

        if (pChar != NULL) {
            pChar->nLife = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP);
            pChar->nMana = CHAR_GetAttr(pChar, CHAR_ATTR_MAX_MP);
        }
    }
    SV_MainCharacterSet(PLAYER_pMainPlayer);
    SV_TSkillPointSet(CHAR_GetSkillPoint(PLAYER_pMainPlayer));
    SV_TStatPointSet(CHAR_GetStatusPoint(PLAYER_pMainPlayer));
    GAMEINFO_nActiveSlot = (uint8_t)nSlot;
    CHECK(__real_SAVE_Save());
    printf("kept slot %d\n", nSlot + 1);
}

static void KeepSaves(void)
{
    CHAR *pHero = PLAYER_pMainPlayer;

    for (int i = PARTY_MAX - 1; i >= 0; i--) { /* he has met two more knights: a healer and a bow are more use */
        CHAR *pChar = PARTY_GetMember(i);

        if (pChar != NULL && pChar != pHero)
            CHECK(MERCENARYSYSTEM_ExcludeParty(pChar));
    }
    Hire(42 + CHAR_CLASS_PRIEST);
    Hire(42 + CHAR_CLASS_RANGER);
    CHECK(PARTY_GetSize() == PARTY_MAX);
    EmptyBags();
    for (int i = 0; i < INVEN_BAG_QUEST; i++) {
        for (int j = 0; j < INVEN_SLOT_COUNT; j++) {
            ITEM *pItem = INVEN_pItem[i][j];

            if (pItem != NULL && !(ITEM_GetClass(pItem)->nFlags & ITEMCLASS_QUEST))
                INVEN_RemoveItemDirect(i, j);
        }
    }
    MAPSYSTEM_ChangeMap(325, 25, 21, 1);
    for (int i = 0; i < PARTY_MAX; i++) {
        CHAR *pChar = PARTY_GetMember(i);

        if (pChar == NULL)
            continue;
        CHAR_SetLevel(pChar, KEEP_LEVEL);
        printf("member %d: type %d id %d class %d level %d, %d skill points, %d points\n", i, pChar->nType, pChar->nID,
               pChar->nClass, pChar->nLevel, CHAR_GetSkillPoint(pChar), CHAR_GetStatusPoint(pChar));
        KeepDress(pChar, -1);
        if (pChar == pHero)
            KeepTrain(pChar, CHAR_STAT_STR);
        printf("  life %d\n", CHAR_GetAttr(pChar, CHAR_ATTR_MAX_HP));
    }
    INVEN_AddMoney(1500000 - INVEN_GetMoney());
    PLAYER_MakeShortcut(pHero);
    for (int i = 0; i < SKILLTRAINBASE_nRecordCount; i++) {
        const int nActID = SKILLTRAINBASE_GET(i)->nActID;

        if (SKILLTRAINBASE_GET(i)->nClass == pHero->nClass && CHAR_FindAction(pHero, nActID) != NULL)
            PLAYER_AddShortcut(pHero, CHAR_SHORTCUT_ACT, nActID);
    }
    for (int i = 0; i < 4; i++)
        KeepGive(KEEP_POTION, 99);
    for (int i = 0; i < CHAR_SHORTCUT_COUNT; i++) { /* in place of the small ones of the beginning */
        if (PLAYER_ShortcutBar[i].nType == CHAR_SHORTCUT_ITEM && INVEN_GetItemCount(PLAYER_ShortcutBar[i].nID) == 0)
            PLAYER_PutShortcut(pHero, i, CHAR_SHORTCUT_ITEM, KEEP_POTION);
    }
    Settle();
    KeepSave(0);

    QUESTSYSTEM_ChangeQuestState(TRIAL_GetQuestID(), QUESTSTATE_GOING);
    UIPopupMsg_ButtonOKExe(NULL);
    for (int i = 0; i < ELEMENT_COUNT; i++) { /* to try each of them */
        KeepGive(TRIAL_GetItemID(i, TRIALITEM_SHARD), 15);
        ELEMENT_AddPoints(i, 12);
    }
    KeepGive(TRIAL_GetItemID(ELEMENT_FIRE, TRIALITEM_RUNE), ELEMENT_COUNT);
    KeepGive(ARMORTRAIT_GetItemID(ARMORTRAIT_TIERS - 1), 80); /* and some armour */
    KeepGive(ARMORTRAIT_GetItemID(ARMORTRAIT_SIGIL), 6);
    KeepGive(TRIAL_GetItemID(ELEMENT_NATURE, TRIALITEM_CORE), 4);
    for (int i = 0; i < 3; i++)
        CHECK(INVEN_SaveItem(KeepMakeGear(ITEM_GetID(CHAR_GetEquipItem(pHero, CHAR_EQUIP_WEAPON)), 3)));
    KeepSave(1);
}
