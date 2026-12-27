/*
 * Save round trip through src/game/core: APPINFO (appinfo.dat, envinfo.dat, install key),
 * HubSave key/folder, SAVE container (block table + information block), encryption, slot
 * files, connect count, key change and delete. Also a few UTIL_* helpers.
 * Needs no game data; works in ./test_core_save_dir.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/char/autoassist.h"
#include "game/core/appinfo.h"
#include "game/core/autosave.h"
#include "game/core/base64.h"
#include "game/core/core_extern.h"
#include "game/core/encrypt.h"
#include "game/core/hubsave.h"
#include "game/core/mem.h"
#include "game/core/save.h"
#include "game/core/util.h"
#include "platform/core_os.h"
#include "platform/vfs.h"
#include "test_platform.h"

static int s_nFailed;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

/* Builds a slot buffer the way SAVE_Save lays it out, with dummy gameplay blocks. */
static int build_slot(uint8_t *pBuffer)
{
    uint8_t *pTable = pBuffer + SAVE_TABLE_OFFSET;
    uint8_t *p = pBuffer + SAVE_DATA_OFFSET;
    int nBlock;
    int nSize;

    memset(pBuffer, 0, SAVE_TABLE_OFFSET);
    nSize = SAVE_SaveInformation(p);
    SAVE_SetBlockInfo(pTable, SAVE_BLOCK_INFORMATION, p, nSize);
    p += nSize;
    for (nBlock = SAVE_BLOCK_PLAYER; nBlock < SAVE_BLOCK_COUNT; nBlock++) {
        int i;

        nSize = 4 + nBlock;
        if (nBlock == SAVE_BLOCK_CHARACTER) {
            /* character block: u8 count, {u16 offset, u16 size} x2, then the records */
            p[0] = 2;
            SAVE_SetCharacterBlockInfo(p, 0, p + 9, 3);
            SAVE_SetCharacterBlockInfo(p, 1, p + 12, 5);
            memcpy(p + 9, "abc", 3);
            memcpy(p + 12, "defgh", 5);
            nSize = 17;
        } else {
            for (i = 0; i < nSize; i++)
                p[i] = (uint8_t)(nBlock * 16 + i);
        }
        SAVE_SetBlockInfo(pTable, nBlock, p, nSize);
        p += nSize;
    }
    return (int)(p - pBuffer);
}

static void test_appinfo(void)
{
    char szKey[APPINFO_KEY_SIZE];

    CHECK(APPINFO_Initialize());
    CHECK(strlen(APPINFO_GetKey()) == 32);
    strcpy(szKey, APPINFO_GetKey());
    CHECK(APPINFO_GetLang() == APPENV_LANG_UNSET);
    CHECK(APPINFO_GetShadow() && APPINFO_GetWeather() && APPINFO_GetCriticalEffect());

    APPINFO_SetVolume(3);
    APPINFO_SetLang(2);
    CHECK(APPINFO_SetShadow(0) == APPENV_GRAPHIC_SHADOW);
    CHECK(!AUTOSAVE_IsOn()); /* PORT: off unless the player turns it on */
    CHECK(AUTOASSIST_IsLootOn() && AUTOASSIST_GetPotion() == AUTOASSIST_POTION_OFF); /* as in older files */
    CHECK(g_sEnv.bAutoSave == 1);
    AUTOASSIST_StepPotion(-1);
    CHECK(AUTOASSIST_GetPotion() == AUTOASSIST_POTION_70 && strcmp(AUTOASSIST_GetPotionText(), "70%") == 0);
    AUTOASSIST_StepPotion(1);
    CHECK(AUTOASSIST_GetPotion() == AUTOASSIST_POTION_OFF);
    AUTOASSIST_StepPotion(1);
    AUTOASSIST_StepPotion(1);
    AUTOASSIST_SetLoot(0);
    AUTOSAVE_Set(1);
    CHECK(APPINFO_SaveEnv());
    memset(&g_sEnv, 0, sizeof g_sEnv);
    CHECK(APPINFO_LoadEnv());
    CHECK(APPINFO_GetVolume() == 3 && APPINFO_GetLang() == 2 && !APPINFO_GetShadow());
    CHECK(AUTOSAVE_IsOn());
    CHECK(!AUTOASSIST_IsLootOn() && AUTOASSIST_GetPotion() == AUTOASSIST_POTION_50);
    CHECK(strcmp(APPINFO_GetKey(), szKey) == 0);

    APPINFO_nEtcInfo = 0xa5;
    APPINFO_nEtcInfo2 = 0x01;
    CHECK(APPINFO_Save());
    APPINFO_nEtcInfo = 0;
    APPINFO_nEtcInfo2 = 0;
    CHECK(APPINFO_Load());
    CHECK(APPINFO_nEtcInfo == 0xa5 && APPINFO_nEtcInfo2 == 0x01);

    {
        uint64_t a = APPINFO_AllocateItemUID();
        uint64_t b = APPINFO_AllocateItemUID();
        CHECK(a != b);
        CHECK(APPINFO_GetItemUID() == b);
    }
}

static void test_save(void)
{
    uint8_t *pBuffer = SAVE_AllocateMemory();
    uint8_t *pLoaded = NULL;
    uint8_t aCopy[512];
    const uint8_t *pBlock = NULL;
    unsigned nCharSize = 0;
    int nSize, nLoaded = 0;
    const char *szKey;

    CHECK(pBuffer != NULL);
    if (pBuffer == NULL)
        return;
    szKey = HubSave_GetKey();
    CHECK(szKey[0] != '\0' && HubSave_keyType == HUBSAVE_KEY_DEVICE);
    CHECK(strcmp(szKey, APPINFO_GetKey()) == 0);
    CHECK(!SAVE_IsExist());

    GAMEINFO_nActiveSlot = 1;
    GAMEINFO_nConnectCount = 7;
    GAMEINFO_nCreateTime = 1234567890123LL;
    nSize = build_slot(pBuffer);
    CHECK(nSize < (int)sizeof aCopy);
    memcpy(aCopy, pBuffer, (size_t)nSize);

    CHECK(SAVE_SaveData(1, pBuffer, nSize));
    CHECK(SAVE_IsExist() && SAVE_CheckFile());
    CHECK(SAVE_LoadData(1, &pLoaded, &nLoaded));
    CHECK(nLoaded == nSize);
    if (pLoaded != NULL && nLoaded == nSize) {
        CHECK(memcmp(pLoaded, aCopy, (size_t)nSize) == 0);
        SAVE_LoadBlock(pLoaded, SAVE_BLOCK_INFORMATION, &pBlock);
        GAMEINFO_nConnectCount = 0;
        GAMEINFO_nCreateTime = 0;
        CHECK(SAVE_LoadInformation(pBlock));
        CHECK(SAVE_nSlotNumber == 1 && SAVE_nVersion == SAVE_FORMAT_VERSION);
        CHECK(SAVE_nBuildNumber == SAVE_BUILD_NUMBER);
        CHECK(GAMEINFO_nConnectCount == 7 && GAMEINFO_nCreateTime == 1234567890123LL);
        CHECK(g_SlotCreateTime[1] == 1234567890123LL && g_SlotLatestSaveTime[1] > 0);
        CHECK(SAVE_IsValidInformation(1) && !SAVE_IsValidInformation(2));
        CHECK(SAVE_GetConnectCountFromBlock(pBlock) == 7);
        SAVE_LoadBlock(pLoaded, SAVE_BLOCK_ETC, &pBlock);
        CHECK(pBlock[0] == 6 * 16 && pBlock[9] == 6 * 16 + 9);
        CHECK(SAVE_LoadCharacterInfoBlock(pLoaded, 1, &pBlock, &nCharSize));
        CHECK(nCharSize == 5 && memcmp(pBlock, "defgh", 5) == 0);
        CHECK(!SAVE_LoadCharacterInfoBlock(pLoaded, 2, &pBlock, &nCharSize));
        MEM_Free(pLoaded);
    }

    CHECK(SAVE_GetConnectCount(1) == 7);
    CHECK(SAVE_SetConnectCount(1, 42));
    CHECK(SAVE_GetConnectCount(1) == 42);
    CHECK(SAVE_GetConnectCount(2) == -1);

    /* wrong key fails, key change keeps the content */
    { /* the 8-bit sum accepts a wrong key once in 256 times; three in a row are an error */
        static const char *const aszWrong[] = { "not-the-key", "nor-this-one", "wrong" };
        int nAccepted = 0;

        for (int i = 0; i < 3; i++) {
            if (SAVE_LoadDataAsKey(1, &pLoaded, &nLoaded, aszWrong[i])) {
                MEM_Free(pLoaded);
                nAccepted++;
            }
        }
        CHECK(nAccepted < 3);
    }
    CHECK(SAVE_ChangeKey(1, szKey, "other-key"));
    CHECK(!SAVE_LoadData(1, &pLoaded, &nLoaded));
    CHECK(SAVE_LoadDataAsKey(1, &pLoaded, &nLoaded, "other-key"));
    if (pLoaded != NULL) {
        CHECK(nLoaded == nSize);
        MEM_Free(pLoaded);
    }

    SAVE_FileDelete();
    CHECK(!SAVE_IsExist());
    MEM_Free(pBuffer);
}

static void test_encrypt(void)
{
    uint8_t aData[16 + ENCRYPT_TRAILER_SIZE];
    uint8_t aPlain[16];
    int i;

    for (i = 0; i < 16; i++)
        aPlain[i] = aData[i] = (uint8_t)(i * 7);
    CHECK(ENCRYPT_Process2(aData, 16, 0, "key"));
    CHECK(memcmp(aData, aPlain, 16) != 0);
    CHECK(ENCRYPT_Process2(aData, 16, 1, "key"));
    CHECK(memcmp(aData, aPlain, 16) == 0);
}

static void test_base64(void)
{
    static const char szText[] = "Inotia 4: Assassin of Berkel - a 64-byte line break test.......!!";
    char szApache[128];
    char *szOut = NULL;
    uint8_t *pDecoded = NULL;
    size_t nOut = 0, nDecoded = 0;
    int n = (int)strlen(szText);

    CHECK(Base64encode(szApache, "ABCD", 4) == 9 && strcmp(szApache, "QUJDRA==") == 0);
    CHECK(Base64decode_len("QUJDRA==") == 7);
    CHECK(Base64decode(szApache, "QUJDRA==") == 4 && memcmp(szApache, "ABCD", 5) == 0);

    CHECK(Base64Encode((const uint8_t *)szText, (size_t)n, 1, &szOut, &nOut) == 0);
    if (szOut != NULL) {
        CHECK(strlen(szOut) == nOut && szOut[64] == '\r' && szOut[65] == '\n');
        CHECK(Base64Decode(szOut, nOut, &pDecoded, &nDecoded) == 0);
        CHECK(nDecoded == (size_t)n && pDecoded != NULL && memcmp(pDecoded, szText, (size_t)n) == 0);
        free(pDecoded);
        free(szOut);
    }
}

static void test_util(void)
{
    char sz[32];
    UTILRECT r = { 2, 3, 1, 1 }, add = { 0, 5, 1, 1 };

    UTIL_ItoaAsCurrency(1234567, sz);
    CHECK(strcmp(sz, "1,234,567") == 0);
    UTIL_ItoaAsCurrency(999, sz);
    CHECK(strcmp(sz, "999") == 0);
    UTIL_Itoa(40213, sz);
    CHECK(strcmp(sz, "40213") == 0);
    UTIL_AddRect(&r, &add);
    CHECK(r.nX == 0 && r.nY == 3 && r.nW == 3 && r.nH == 3);
    CHECK(UTIL_GetBitValue(0xe0, 7, 5) == 7);
    CHECK(UTIL_SetBitValue(0x1f, 7, 5, 2) == 0x5f);
    CHECK(UTIL_Calculate(9, 3, 4) == 81 && UTIL_Calculate(6, 200, 500) == 100);
    CHECK(UTIL_Calculate(7, 200, 500) == 300 && UTIL_Calculate(8, 200, 500) == 100);
    CHECK(UTIL_GetDirection(0, 0, 10, 2) == DIR_RIGHT && UTIL_GetDirection(0, 0, 1, -9) == DIR_UP);
    CHECK(UTIL_GetPreviousNumber(0, 4) == 3 && UTIL_GetNextNumber(3, 4) == 0);
}

int main(void)
{
    const char *szDir = "test_core_save_dir";
    char szCmd[256];

    snprintf(szCmd, sizeof szCmd, "rm -rf %s", szDir);
    if (system(szCmd) != 0)
        fprintf(stderr, "could not clear %s\n", szDir);
    core_os_mkdir(szDir);
    vfs_init(szDir, szDir);
    test_platform_init(0, 0);
    MEM_Create();

    test_encrypt();
    test_util();
    test_base64();
    test_appinfo();
    test_save();

    MEM_Destroy();
    if (s_nFailed != 0) {
        fprintf(stderr, "test_core_save: %d checks failed\n", s_nFailed);
        return 1;
    }
    printf("test_core_save: ok\n");
    return 0;
}
