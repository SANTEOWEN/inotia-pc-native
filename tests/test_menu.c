/* What is behind the main menu, as far as it runs without a display: the
 * serialisers of a save slot, SAVE_Save, the slot list with its states, a
 * damaged file and deleting. Works in ./test_menu_dir.
 *   test_menu RAW_DIR
 * RAW_DIR is the output of "assetx --raw"; exits 77 (skipped) without it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/char.h"
#include "game/char/charsystem.h"
#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/core/appinfo.h"
#include "game/core/map.h"
#include "game/core/exceldata.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/item/item.h"
#include "game/menu/menu.h"
#include "game/menu/menu_extern.h"
#include "game/sys/securevar.h"
#include "platform/core_os.h"
#include "platform/vfs.h"
#include "game/sys/memorytext.h"
#include "test_char_systems.h"
#include "test_platform.h"

static int s_nFailed;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

static uint8_t s_aBuffer[SAVE_BUFFER_SIZE];

static ITEM *make_item(int nID, int64_t nValue)
{
    ITEM *pItem = ITEMPOOL_Allocate();

    pItem->nUID = APPINFO_AllocateItemUID();
    pItem->nInfo = (uint16_t)(nID << 6 | 3 << 2);
    pItem->nValue = nValue;
    pItem->nMagicRate = 40;
    pItem->nSocket = 0x21;
    pItem->nEnchant = 0x1234;
    return pItem;
}

static CHAR *make_hero(void)
{
    CHAR *pChar = CHARSYSTEM_Allocate();
    char szName[] = "Hero";
    int i;

    pChar->nType = CHAR_TYPE_PLAYER;
    pChar->nClass = CHAR_CLASS_PRIEST;
    pChar->nLevel = 37;
    CHAR_SetName(pChar, szName);
    CHAR_SetSituation(pChar, CHAR_STATE_NORMAL);
    CHAR_SetStatusPoint(pChar, 300);
    CHAR_SetSkillPoint(pChar, 9);
    CHAR_SetExperience(pChar, 1234567);
    pChar->nLife = 4321;
    pChar->nMana = 1234;
    pChar->nX = 408;
    pChar->nY = 200;
    pChar->nDirection = 3;
    pChar->nSkillOpen = 0xbeef;
    pChar->ai.nUsage = 0x13;
    pChar->nDisplayFlags = 0x1e;
    for (i = 0; i < CHAR_STAT_COUNT; i++) {
        CHAR_SetStatBase(pChar, i, 10 + i);
        CHAR_SetStatMain(pChar, i, 300 + i);
        CHAR_SetStatBonus(pChar, i, i);
    }
    pChar->pEquip[CHAR_EQUIP_WEAPON] = make_item(77, 100 << 25 | 5);
    CHECK(ITEM_AddOptionEx(pChar->pEquip[CHAR_EQUIP_WEAPON], ITEMOPT_KIND_JEWEL, 12, -34));
    CHECK(CHAR_LearnAction(pChar, 0, 1) != NULL);
    CHECK(CHAR_LearnAction(pChar, 90, 4) != NULL);
    CHAR_SetDefaultInfo(pChar); /* the default actions, as after loading */
    CHAR_SetShortcutType(pChar, 5, CHAR_SHORTCUT_ITEM);
    CHAR_SetShortcutID(pChar, 5, 501);
    pChar->aSkillGrade[15] = 0x7a;
    return pChar;
}

static void check_hero(const CHAR *pChar)
{
    const ITEM *pItem = CHAR_GetEquipItem(pChar, CHAR_EQUIP_WEAPON);

    CHECK(pChar->nClass == CHAR_CLASS_PRIEST && pChar->nLevel == 37);
    CHECK(strcmp(CHAR_GetName(pChar), CHARSYSTEM_pHeroName) == 0); /* the game names the hero itself */
    CHECK(CHAR_GetStatusPoint(pChar) == 300 && CHAR_GetSkillPoint(pChar) == 9);
    CHECK(CHAR_GetExperience(pChar) == 1234567);
    CHECK(pChar->nLife == 4321 && pChar->nMana == 1234);
    CHECK(pChar->nSkillOpen == 0xbeef && pChar->ai.nUsage == 0x13 && pChar->nDisplayFlags == 0x1e);
    CHECK(CHAR_GetStatBase(pChar, 4) == 14 && CHAR_GetStatMain(pChar, 4) == 304);
    CHECK(CHAR_GetStatBonus(pChar, 4) == 4);
    CHECK(pItem != NULL && ITEM_GetID(pItem) == 77 && ITEM_GetGrade(pItem) == 3);
    if (pItem != NULL) {
        CHECK((int32_t)pItem->nValue == (100 << 25 | 5) && pItem->nEnchant == 0x1234);
        CHECK(pItem->nMagicRate == 40 && pItem->nSocket == 0x21);
        CHECK(pItem->pOption != NULL && pItem->pOption->nValue == -34 &&
              pItem->pOption->nInfo == (ITEMOPT_KIND_JEWEL << 13 | 12) && pItem->pOption->pNext == NULL);
    }
    CHECK(CHAR_FindAction((CHAR *)pChar, 90) != NULL && CHAR_FindAction((CHAR *)pChar, 90)->nLevel == 4);
    CHECK(CHAR_GetShortcutType(pChar, 5) == CHAR_SHORTCUT_ITEM && CHAR_GetShortcutID(pChar, 5) == 501);
    CHECK(pChar->aSkillGrade[15] == 0x7a);
}

static void test_character(void)
{
    CHAR *pHero = make_hero();
    CHAR *pCopy = CHARSYSTEM_Allocate();
    const int nSize = SAVE_SaveCharacter(s_aBuffer, pHero);

    CHECK(nSize > 0);
    CHECK(SAVE_LoadCharacter(s_aBuffer, pCopy));
    check_hero(pCopy);
    CHECK(SAVE_SaveCharacter(s_aBuffer + nSize, pCopy) == nSize);
    CHECK(memcmp(s_aBuffer, s_aBuffer + nSize, (size_t)nSize) == 0);
    CHARSYSTEM_Free(pHero);
    CHARSYSTEM_Free(pCopy);
}

static void test_blocks(void)
{
    ITEM *pItem;
    int nSize;

    INVEN_nMoney = 987654;
    INVEN_pBagSlot[0] = make_item(4, 16);
    INVEN_pItem[0][15] = make_item(5, 7 << 25);
    nSize = SAVE_SaveInventory(s_aBuffer);
    INVEN_Initialize();
    CHECK(SAVE_LoadInventory(s_aBuffer));
    CHECK(INVEN_GetMoney() == 987654 && INVEN_pBagSlot[1] == NULL && INVEN_pItem[0][0] == NULL);
    pItem = INVEN_pItem[0][15];
    CHECK(pItem != NULL && ITEM_GetID(pItem) == 5 && pItem->nValue == 7 << 25);
    CHECK(SAVE_SaveInventory(s_aBuffer) == nSize);

    /* events: a flag, a moved NPC, a hidden name */
    SAVE_nBuildNumber = SAVE_BUILD_NUMBER;
    EVTSYSTEM_nEventStateSize = 76;
    EVTSYSTEM_SetEventState(601, 1);
    CHECK(CHARLOCSYSTEM_Add(CHAR_TYPE_NPC, 41, 300, 22, 21, 2));
    CHECK(NAMEHIDESYSTEM_Add(CHAR_TYPE_NPC, 611));
    SAVE_SaveEvent(s_aBuffer);
    EVTSYSTEM_SetEventState(601, 0);
    CHARLOCSYSTEM_nCount = 0;
    NAMEHIDESYSTEM_nCount = 0;
    CHECK(SAVE_LoadEvent(s_aBuffer));
    CHECK(EVTSYSTEM_pEventState[601 >> 3] == 1 << (601 & 7));
    CHECK(CHARLOCSYSTEM_nCount == 1 && CHARLOCSYSTEM_pPool[0].nMapID == 300 &&
          CHARLOCSYSTEM_pPool[0].nY == 21 && CHARLOCSYSTEM_pPool[0].nDirection == 2);
    CHECK(NAMEHIDESYSTEM_nCount == 1 && NAMEHIDESYSTEM_pPool[0].nID == 611);

    /* a file with more events than the game knows is read to the end */
    s_aBuffer[0] = 76;
    EVTSYSTEM_nEventStateSize = 70;
    CHARLOCSYSTEM_nCount = 0;
    NAMEHIDESYSTEM_nCount = 0;
    CHECK(SAVE_LoadEvent(s_aBuffer));
    CHECK(CHARLOCSYSTEM_nCount == 1 && NAMEHIDESYSTEM_nCount == 1);
}

/* SAVE_Save, then what the slot list makes of the file */
static void test_slots(void)
{
    CHAR *pHero = make_hero();
    char szName[128];
    const SAVESLOT *pSlot;
    int hFile;

    CHECK(!SAVE_IsExist());
    SAVE_CreateSaveSlot();
    CHECK(SAVE_GetSaveSlot(0)->nState == SAVESLOT_EMPTY && SAVE_GetSaveSlot(3)->nState == SAVESLOT_EMPTY);
    CHECK(SAVE_GetSaveSlot(4) == NULL);

    GAMEINFO_Create();
    GAMEINFO_nActiveSlot = 2;
    pHero->nMercenarySlot = 0;
    CHARSYSTEM_nHeroMercenarySlot = 0;
    MERCENARYSYSTEM_pSlotList[0].nFlags |= MERCENARYSLOT_USED;
    PARTY_AddMember(0, pHero);
    PLAYER_pMainPlayer = pHero;
    PLAYER_SetActivePlayer(pHero);
    SV_MainCharacterSet(pHero);
    SV_GoldSet(INVEN_nMoney);
    SV_TStatPointSet(CHAR_GetStatusPoint(pHero));
    SV_TSkillPointSet(CHAR_GetSkillPoint(pHero));
    SAVE_bSaveFlag = 1; /* as GAME_Initialize */
    MAP_nID = 7;
    CHECK(SAVE_Save());
    SAVE_CreateSaveSlot();
    CHECK(SAVE_GetSaveSlot(2)->nState == SAVESLOT_USED && !SAVE_GetSaveSlot(2)->bMaster);
    SAVE_DestroySaveSlot();
    MASTERMODE_Set(1); /* offline: the end of the last block */
    CHECK(!BOSSPITY_Count(273, 0) && !BOSSPITY_Count(273, 0));
    CHECK(SAVE_Save());
    MASTERMODE_Initialize();
    CHECK(SAVE_LoadFile());
    CHECK(MASTERMODE_IsOn() && BOSSPITY_GetCount(273) == 2);
    {
        const int nSize = SAVE_SaveETC(s_aBuffer);

        CHECK(SAVE_LoadETC(s_aBuffer, nSize) && MASTERMODE_IsOn());
        CHECK(SAVE_LoadETC(s_aBuffer, nSize - 8) && !MASTERMODE_IsOn()); /* of an older version */
        CHECK(BOSSPITY_GetCount(273) == 0);
        CHECK(SAVE_LoadETC(s_aBuffer, nSize) && MASTERMODE_IsOn());
    }
    CHECK(SAVE_IsExist());

    SAVE_CreateSaveSlot();
    pSlot = SAVE_GetSaveSlot(2);
    CHECK(SAVE_GetSaveSlot(1)->nState == SAVESLOT_EMPTY);
    CHECK(pSlot->nState == SAVESLOT_USED && pSlot->nMapID == 7 && pSlot->nHero == 0 && pSlot->bMaster);
    CHECK(pSlot->pChar[0] != NULL && pSlot->pChar[1] == NULL && pSlot->pChar[0] != pHero);
    if (pSlot->pChar[0] != NULL)
        check_hero(pSlot->pChar[0]);
    CHECK(SAVE_CheckSaveSlot());

    /* a damaged file */
    SAVE_GetSaveFileName(2, szName);
    hFile = CS_fsOpen(szName, CS_FS_RDWR_CREATE, CS_FS_ACCESS_USER);
    CHECK(hFile >= 0);
    if (hFile >= 0) {
        CS_fsSeek(hFile, 60, 0);
        CS_fsWrite(hFile, "damaged damaged damaged", 23);
        CS_fsClose(hFile);
    }
    SAVE_DestroySaveSlot();
    SAVE_CreateSaveSlot();
    CHECK(SAVE_GetSaveSlot(2)->nState == SAVESLOT_ERROR);

    SAVE_DeleteSlotFile(2);
    SAVE_DestroySaveSlot();
    SAVE_CreateSaveSlot();
    CHECK(SAVE_GetSaveSlot(2)->nState == SAVESLOT_EMPTY && !SAVE_IsExist());
}

int main(int argc, char **argv)
{
    const char *szDir = "test_menu_dir";
    char szCmd[256];
    char szPath[1024];
    FILE *f;

    snprintf(szPath, sizeof szPath, "%s/i_monster.dat", argc > 1 ? argv[1] : ".");
    f = fopen(szPath, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", szPath);
        return 77;
    }
    fclose(f);
    snprintf(szCmd, sizeof szCmd, "rm -rf %s", szDir);
    if (system(szCmd) != 0)
        fprintf(stderr, "could not clear %s\n", szDir);
    core_os_mkdir(szDir);
    vfs_init(argv[1], szDir);
    test_platform_init(0, 0);
    MEM_Create();
    CHECK(APPINFO_Initialize());
    CHECK(EXCELDATA_Create());
    MEMORYTEXT_Create_E("memorytext_e.dat");
    MEMORYTEXT_Create("memorytext_en.dat");
    test_create_char_systems();
    MAPSYSTEM_Create();

    test_character();
    test_blocks();
    test_slots();

    if (s_nFailed != 0) {
        fprintf(stderr, "test_menu: %d checks failed\n", s_nFailed);
        return 1;
    }
    printf("test_menu: ok\n");
    return 0;
}
