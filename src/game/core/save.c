/* save.c - SAVE_*: slot file container, keys, information block.
 * Source: /tmp/work/decomp_raw/src/SAVE.c (+ the unnamed helpers
 * FUN_001df14c, FUN_001df2f4, FUN_001db9ac). Format: save.h. */
#include "game/core/save.h"

#include <string.h>

#include "game/core/appinfo.h"
#include "game/core/core_extern.h"
#include "game/core/encrypt.h"
#include "game/core/file.h"
#include "game/core/hubsave.h"
#include "game/core/map.h"
#include "game/core/mem.h"
#include "game/core/snasys.h"
#include "game/todo.h"
#include "game/ui/popup.h"

uint32_t SAVE_nVersion;
uint8_t  SAVE_nSlotNumber;
uint16_t SAVE_nMapID;
uint32_t SAVE_nBuildNumber;
uint8_t  SAVE_nHeroMercenarySlot;
uint8_t  SAVE_nPartyMercenarySlot[3];
uint8_t  SAVE_nMainMercenarySlot;
uint8_t  SAVE_nActiveMercenarySlot;
uint8_t  SAVE_nLiveMercenarySlot; /* .data in the original; initial value not checked */
uint8_t  SAVE_bSaveFlag;
SAVESLOT SAVE_pSaveSlot[SAVE_SLOT_COUNT];
int64_t  g_SlotCreateTime[SAVE_SLOT_COUNT];
int64_t  g_SlotLatestSaveTime[SAVE_SLOT_COUNT];

_Static_assert(sizeof(SAVESLOT) == 29, "SAVE_pSaveSlot entry");

/* DAT_003020c4 / DAT_003020c8: results of the last slot restore */
static int      s_nLastRestoreError;
static uint32_t s_nLastRestoredSlotMask;

#define SAVE_NAME_SIZE 128
#define SAVE_TEMP_SUFFIX ".tmp"
/* a name must leave room for ".tmp" in SAVE_NAME_SIZE */
#define SAVE_NAME_MAX_LENGTH (SAVE_NAME_SIZE - 4)

/* 0x001daa98 size 44 */
uint8_t *SAVE_AllocateMemory(void)
{
    uint8_t *p = (uint8_t *)MEM_Malloc(SAVE_BUFFER_SIZE);

    if (p == NULL) {
        SNASYS_UnloadAll();
        p = (uint8_t *)MEM_Malloc(SAVE_BUFFER_SIZE);
    }
    return p;
}

/* 0x001daac4 size 128: "<md5(key)>/save<N>.dat" */
void SAVE_GetSaveFileName(int nSlot, char *szOut)
{
    char szFile[SAVE_NAME_SIZE];
    char szFolder[SAVE_NAME_SIZE];

    CS_knlSprintk(szFile, "save%d.dat", nSlot);
    HubSave_GetFolderName(HubSave_GetKey(), szFolder, sizeof szFolder);
    HubSave_MakeFullName(szOut, szFolder, szFile);
}

/* 0x001dab44 size 224
 * The character block starts with a u8 count and then {u16 offset, u16 size}
 * per character; offsets are relative to the block. */
int SAVE_LoadCharacterInfoBlock(const uint8_t *pData, unsigned nIndex, const uint8_t **ppBlock,
                                unsigned *pnSize)
{
    const uint8_t *p;
    unsigned nBlock;
    unsigned nOffset;

    if (pData == NULL)
        return 0;
    p = pData;
    MEM_Skip_S(&p, SAVE_TABLE_OFFSET + SAVE_BLOCK_CHARACTER * 4);
    nBlock = MEM_ReadUint16_S(&p) + SAVE_TABLE_OFFSET;
    p = pData;
    MEM_Skip_S(&p, (int)nBlock);
    if (nIndex >= MEM_ReadUint8_S(&p))
        return 0;
    MEM_Skip_S(&p, (int)(nIndex * 4));
    nOffset = MEM_ReadUint16_S(&p);
    *pnSize = MEM_ReadUint16_S(&p);
    *ppBlock = pData + nBlock + nOffset;
    return 1;
}

/* 0x001dac24 size 132 */
void SAVE_LoadBlock(const uint8_t *pData, int nBlock, const uint8_t **ppBlock)
{
    const uint8_t *p = pData;

    if (pData == NULL)
        return;
    MEM_Skip_S(&p, nBlock * 4 + SAVE_TABLE_OFFSET);
    *ppBlock = pData + MEM_ReadUint16_S(&p) + SAVE_TABLE_OFFSET;
}

/* 0x001daca8 size 56 */
void SAVE_SetBlockInfo(uint8_t *pTable, int nBlock, const uint8_t *pBlock, int nSize)
{
    uint8_t *pEntry = pTable + nBlock * 4;

    MEM_WriteUint16(pEntry, (uint16_t)(pBlock - pTable));
    MEM_WriteUint16(pEntry + 2, (uint16_t)nSize);
}

/* 0x001dace0 size 60: entry nIndex of a character block table (after its u8 count). */
void SAVE_SetCharacterBlockInfo(uint8_t *pTable, int nIndex, const uint8_t *pBlock, int nSize)
{
    uint8_t *pEntry = pTable + (nIndex * 4 + 1);

    MEM_WriteUint16(pEntry, (uint16_t)(pBlock - pTable));
    MEM_WriteUint16(pEntry + 2, (uint16_t)nSize);
}

/* 0x001dad1c size 936 */
int SAVE_Save(void)
{
    /* SV_* anti-cheat checks (exit on failure), APPINFO_nEtcInfo slot bits,
     * then the seven blocks (save.h) into SAVE_AllocateMemory(), then
     * sub_001db9ac + SAVE_SaveData. Needs the gameplay serialisers. */
    INOTIA_TODO("SAVE_Save");
    return 0;
}

/* 0x001db0c4 size 192: returns the block size (SAVE_INFORMATION_SIZE). */
int SAVE_SaveInformation(uint8_t *p)
{
    uint8_t *pStart = p;

    MEM_WriteUint8_S(&p, GAMEINFO_nActiveSlot);
    MEM_WriteUint32_S(&p, (uint32_t)GAMEINFO_nConnectCount);
    MEM_WriteUint64_S(&p, (uint64_t)GAMEINFO_nCreateTime);
    MEM_WriteUint64_S(&p, (uint64_t)CS_knlCurrentTime());
    MEM_WriteUint32_S(&p, SAVE_APP_VERSION);
    MEM_WriteUint32_S(&p, SAVE_BUILD_NUMBER);
    MEM_WriteUint32_S(&p, SAVE_FORMAT_VERSION);
    return (int)(p - pStart);
}

/* 0x001dbcb8 size 248 */
int SAVE_LoadInformation(const uint8_t *p)
{
    int64_t nSaveTime;

    SAVE_nSlotNumber = MEM_ReadUint8_S(&p);
    GAMEINFO_nConnectCount = MEM_ReadInt32_S(&p);
    GAMEINFO_nCreateTime = (int64_t)MEM_ReadUint64_S(&p);
    nSaveTime = (int64_t)MEM_ReadUint64_S(&p);
    MEM_ReadUint32_S(&p); /* app version */
    SAVE_nBuildNumber = MEM_ReadUint32_S(&p);
    SAVE_nVersion = MEM_ReadUint32_S(&p);
    if (SAVE_nSlotNumber < SAVE_SLOT_COUNT) {
        g_SlotCreateTime[SAVE_nSlotNumber] = GAMEINFO_nCreateTime;
        g_SlotLatestSaveTime[SAVE_nSlotNumber] = nSaveTime;
    }
    return 1;
}

/* 0x001dbb44 size 40 */
int SAVE_IsValidInformation(unsigned nSlot)
{
    return SAVE_nVersion <= SAVE_FORMAT_VERSION && SAVE_nSlotNumber == nSlot;
}

/* 0x001dba98 size 172 */
int SAVE_SaveData(int nSlot, uint8_t *pData, int nSize)
{
    const char *szKey = HubSave_GetKey();
    char szName[SAVE_NAME_SIZE];

    SAVE_GetSaveFileName(nSlot, szName);
    return SAVE_SaveDataAsNameAndKey(szName, pData, nSize, szKey);
}

/* 0x001df14c size 256 (unnamed; the body of SAVE_LoadDataAsNameAndKey)
 * Reads and decrypts a whole file of nMinSize..SAVE_MAX_FILE_SIZE bytes.
 * *ppData is a MEM block; *pnSize excludes the 3-byte trailer. */
static int sub_001df14c(const char *szName, uint8_t **ppData, int *pnSize, const char *szKey, int nMinSize)
{
    uint8_t *pData;
    int hFile;
    int nSize;
    int nRead;

    if (ppData == NULL || pnSize == NULL)
        return 0;
    hFile = FILE_Open(szName, 1, 1);
    if (hFile < 0)
        return 0;
    nSize = FILE_GetSizeFromHandle(hFile);
    if (nSize < 0 || nSize < nMinSize || nSize > SAVE_MAX_FILE_SIZE ||
        (pData = (uint8_t *)MEM_Malloc((size_t)nSize)) == NULL) {
        FILE_Close(hFile);
        return 0;
    }
    nRead = FILE_Read(hFile, pData, nSize);
    FILE_Close(hFile);
    if (nRead != nSize || !ENCRYPT_Process2(pData, nSize - ENCRYPT_TRAILER_SIZE, 1, szKey)) {
        MEM_Free(pData);
        return 0;
    }
    *ppData = pData;
    *pnSize = nSize - ENCRYPT_TRAILER_SIZE;
    return 1;
}

/* 0x001df2f4 size 452 (unnamed)
 * Loads save<nSlot>.dat (or its .tmp when bTemp) with the current key; Hub
 * users fall back to the "Hub2uniqueDeviceId" key, device-key users get a
 * legacy migration attempt. */
static int sub_001df2f4(int nSlot, int bTemp, uint8_t **ppData, int *pnSize)
{
    char szName[SAVE_NAME_SIZE];
    char szTemp[SAVE_NAME_SIZE];
    const char *szPath = szName;
    int bOk;

    if (HubSave_GetKey()[0] == '\0')
        return 0;
    SAVE_GetSaveFileName(nSlot, szName);
    if (bTemp) {
        if (strlen(szName) >= SAVE_NAME_MAX_LENGTH)
            return 0;
        CS_knlSprintk(szTemp, "%s%s", szName, SAVE_TEMP_SUFFIX);
        szPath = szTemp;
    }
    bOk = sub_001df14c(szPath, ppData, pnSize, HubSave_GetKey(), SAVE_MIN_SLOT_FILE);
    if (!bOk && HubSave_keyType == HUBSAVE_KEY_HUB) {
        char szDeviceKey[56];

        memset(szDeviceKey, 0, sizeof szDeviceKey);
        CS_hlpGetAppProperty("Hub2uniqueDeviceId", szDeviceKey, 0x32, NULL);
        bOk = sub_001df14c(szPath, ppData, pnSize, szDeviceKey, SAVE_MIN_SLOT_FILE);
    }
    if (!bTemp && !bOk && HubSave_keyType == HUBSAVE_KEY_DEVICE && HubSave_MigrateLegacySlot(nSlot))
        bOk = sub_001df14c(szPath, ppData, pnSize, HubSave_GetKey(), SAVE_MIN_SLOT_FILE);
    return bOk;
}

/* 0x001db9ac size 236 (unnamed): backs up a slot file the current key cannot read. */
static void sub_001db9ac(int nSlot)
{
    char szName[SAVE_NAME_SIZE];
    uint8_t *pData;
    int nSize;

    if (HubSave_GetKey()[0] == '\0')
        return;
    SAVE_GetSaveFileName(nSlot, szName);
    if (!FILE_IsExist(szName))
        return;
    if (sub_001df2f4(nSlot, 0, &pData, &nSize))
        MEM_Free(pData);
    else
        HubSave_BackupFile(szName);
}

static const uint8_t *save_Block(const uint8_t *pData, int nBlock)
{
    const uint8_t *pTable = pData + SAVE_TABLE_OFFSET;
    return pTable + MEM_ReadUint16(pTable + nBlock * 4);
}

/* 0x001dbb6c size 316: loads the active slot into the game. */
int SAVE_LoadFile(void)
{
    uint8_t *pData = NULL;
    int nSize;
    int bOk = 0;

    if (!sub_001df2f4(GAMEINFO_nActiveSlot, 0, &pData, &nSize))
        return 0;
    SAVE_LoadInformation(save_Block(pData, SAVE_BLOCK_INFORMATION));
    if (SAVE_nVersion <= SAVE_FORMAT_VERSION && SAVE_nSlotNumber == GAMEINFO_nActiveSlot) {
        SAVE_LoadPlayer(save_Block(pData, SAVE_BLOCK_PLAYER));
        bOk = SAVE_LoadInventory(save_Block(pData, SAVE_BLOCK_INVENTORY)) &&
              SAVE_LoadQuest(save_Block(pData, SAVE_BLOCK_QUEST)) &&
              SAVE_LoadEvent(save_Block(pData, SAVE_BLOCK_EVENT));
        if (bOk)
            SAVE_LoadETC(save_Block(pData, SAVE_BLOCK_ETC));
    }
    if (pData != NULL)
        MEM_Free(pData);
    return bOk;
}

/* 0x001dbca8 size 16 */
int SAVE_LoadData(int nSlot, uint8_t **ppData, int *pnSize)
{
    return sub_001df2f4(nSlot, 0, ppData, pnSize);
}

/* 0x001def14 size 396
 * Encrypts pData in place (it needs nSize + 3 bytes) and writes it to
 * szName through szName.tmp. */
int SAVE_SaveDataAsNameAndKey(const char *szName, uint8_t *pData, int nSize, const char *szKey)
{
    char szTemp[SAVE_NAME_SIZE];
    char szFolder[SAVE_NAME_SIZE];

    szTemp[0] = '\0';
    if (pData != NULL && nSize >= 1 && szKey != NULL && szKey[0] != '\0' && nSize <= SAVE_MAX_DATA_SIZE &&
        ENCRYPT_Process2(pData, nSize, 0, szKey)) {
        HubSave_GetFolderName(HubSave_GetKey(), szFolder, sizeof szFolder);
        if (CS_fsIsExist(szFolder, 1) != 0)
            HubSave_MakeFolder(szFolder);
        if (szName != NULL && strlen(szName) < SAVE_NAME_MAX_LENGTH) {
            int hFile;

            CS_knlSprintk(szTemp, "%s%s", szName, SAVE_TEMP_SUFFIX);
            hFile = FILE_Open(szTemp, 4, 1);
            if (hFile >= 0) {
                int nWritten = FILE_Write(hFile, pData, nSize + ENCRYPT_TRAILER_SIZE);
                int nClose = FILE_Close(hFile);

                if (nWritten == nSize + ENCRYPT_TRAILER_SIZE && nClose >= 0 &&
                    CS_fsRename(szTemp, szName, 1) == 0)
                    return 1;
            }
        }
    }
    if (szTemp[0] != '\0' && FILE_IsExist(szTemp))
        CS_fsRemove(szTemp, 1);
    return 0;
}

/* 0x001df0a0 size 164 */
int SAVE_SaveDataAsKey(int nSlot, uint8_t *pData, int nSize, const char *szKey)
{
    char szName[SAVE_NAME_SIZE];

    SAVE_GetSaveFileName(nSlot, szName);
    return SAVE_SaveDataAsNameAndKey(szName, pData, nSize, szKey);
}

/* 0x001df144 size 8 */
int SAVE_LoadDataAsNameAndKey(const char *szName, uint8_t **ppData, int *pnSize, const char *szKey)
{
    return sub_001df14c(szName, ppData, pnSize, szKey, 4);
}

/* 0x001df24c size 168 */
int SAVE_LoadDataAsKey(int nSlot, uint8_t **ppData, int *pnSize, const char *szKey)
{
    char szName[SAVE_NAME_SIZE];

    SAVE_GetSaveFileName(nSlot, szName);
    return sub_001df14c(szName, ppData, pnSize, szKey, SAVE_MIN_SLOT_FILE);
}

/* 0x001df4b8 size 284: re-encrypts a slot file with another key. */
int SAVE_ChangeKey(int nSlot, const char *szOldKey, const char *szNewKey)
{
    char szName[SAVE_NAME_SIZE];
    uint8_t *pData;
    int nSize;
    int bOk;

    SAVE_GetSaveFileName(nSlot, szName);
    if (!sub_001df14c(szName, &pData, &nSize, szOldKey, SAVE_MIN_SLOT_FILE))
        return 0;
    SAVE_GetSaveFileName(nSlot, szName);
    bOk = SAVE_SaveDataAsNameAndKey(szName, pData, nSize, szNewKey);
    MEM_Free(pData);
    return bOk;
}

/* 0x001dc97c size 20 */
void SAVE_SetConnectCountFromBlock(uint8_t *pInformation, int64_t nCount)
{
    GAMEINFO_nConnectCount = nCount;
    MEM_WriteUint32(pInformation + 1, (uint32_t)nCount);
}

/* 0x001dc990 size 28 */
uint32_t SAVE_GetConnectCountFromBlock(const uint8_t *pInformation)
{
    return MEM_ReadUint32(pInformation + 1);
}

/* 0x001df5d4 size 280 */
int SAVE_SetConnectCount(int nSlot, int nCount)
{
    uint8_t *pData = NULL;
    int nSize;
    int bOk;

    if (!sub_001df2f4(nSlot, 0, &pData, &nSize))
        return 0;
    GAMEINFO_nConnectCount = nCount;
    MEM_WriteUint32((uint8_t *)save_Block(pData, SAVE_BLOCK_INFORMATION) + 1, (uint32_t)nCount);
    bOk = SAVE_SaveData(nSlot, pData, nSize);
    MEM_Free(pData);
    return bOk;
}

/* 0x001df6ec size 148: -1 when the slot cannot be read. */
int SAVE_GetConnectCount(int nSlot)
{
    uint8_t *pData = NULL;
    int nSize;
    int nCount;

    if (!sub_001df2f4(nSlot, 0, &pData, &nSize))
        return -1;
    nCount = (int)MEM_ReadUint32(save_Block(pData, SAVE_BLOCK_INFORMATION) + 1);
    MEM_Free(pData);
    return nCount;
}

static int save_AnySlotFileExists(void)
{
    char szName[SAVE_NAME_SIZE];
    int i;

    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        SAVE_GetSaveFileName(i, szName);
        if (FILE_IsExist(szName))
            return 1;
    }
    return 0;
}

/* 0x001de034 size 360 */
int SAVE_IsExist(void)
{
    return save_AnySlotFileExists();
}

/* 0x001e0a5c size 380: same test as SAVE_IsExist. */
int SAVE_CheckFile(void)
{
    return save_AnySlotFileExists();
}

/* 0x001e0bd8 size 316: removes every slot file and its .tmp. */
void SAVE_FileDelete(void)
{
    char szName[SAVE_NAME_SIZE];
    char szTemp[SAVE_NAME_SIZE];
    int i;

    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        SAVE_GetSaveFileName(i, szName);
        if (FILE_IsExist(szName))
            CS_fsRemove(szName, 1);
        if (strlen(szName) < SAVE_NAME_MAX_LENGTH) {
            CS_knlSprintk(szTemp, "%s%s", szName, SAVE_TEMP_SUFFIX);
            if (FILE_IsExist(szTemp))
                CS_fsRemove(szTemp, 1);
        }
    }
}

/* 0x001de2dc size 252 */
void SAVE_DeleteSlotFile(unsigned nSlot)
{
    char szName[SAVE_NAME_SIZE];

    SAVE_GetSaveFileName((int)nSlot, szName);
    if (!FILE_IsExist(szName))
        return;
    if (nSlot < SAVE_SLOT_COUNT && SAVE_pSaveSlot[nSlot].bBackup == 1) {
        HubSave_BackupFile(szName);
    } else {
        sub_001db9ac((int)nSlot);
        if (FILE_IsExist(szName))
            CS_fsRemove(szName, 1);
    }
}

/* 0x001dee30 size 40 */
int SAVE_IsOK(void)
{
    return !MAP_IsNoSave(MAP_nID);
}

/* 0x001dee58 size 148: saves from the menu and shows the result (text 15 ok, 16 failed). */
void SAVE_ProcessSave(void (*fpCallback)(intptr_t))
{
    int nText;

    if (MAP_IsNoSave(MAP_nID)) {
        UIPopupMsg_CreateOKFromTextData(0x1a, 0, NULL, 0);
        return;
    }
    KEY_ResetActive();
    if (SAVE_Save()) {
        Tutorialchecksave();
        nText = 0xf;
    } else {
        nText = 0x10;
    }
    UIPopupMsg_CreateOKFromTextData(nText, 0, fpCallback, 0);
    UIPopupMsg_i32EventWaitFrame = 3;
    KEY_SetActive();
}

/* 0x001deeec size 40 */
int SAVE_IsSaveLocation(void)
{
    return !MAP_IsNoSave(MAP_nID);
}

/* 0x001ddc80 size 32 */
SAVESLOT *SAVE_GetSaveSlot(unsigned nSlot)
{
    return nSlot < SAVE_SLOT_COUNT ? &SAVE_pSaveSlot[nSlot] : NULL;
}

/* 0x001e02d4 size 12 */
int SAVE_GetLastRestoreError(void)
{
    return s_nLastRestoreError;
}

/* 0x001e02e0 size 12 */
uint32_t SAVE_GetLastRestoredSlotMask(void)
{
    return s_nLastRestoredSlotMask;
}

/* ---- gameplay blocks: not decompiled yet -------------------------------- */

/* 0x001db184 size 328 */
int SAVE_SavePlayer(uint8_t *p) { (void)p; INOTIA_TODO("SAVE_SavePlayer"); return 0; }
/* 0x001db2cc size 468 */
int SAVE_SaveCharacterAll(uint8_t *p) { (void)p; INOTIA_TODO("SAVE_SaveCharacterAll"); return -1; }
/* 0x001db4a0 size 264 */
int SAVE_SaveInventory(uint8_t *p) { (void)p; INOTIA_TODO("SAVE_SaveInventory"); return 0; }
/* 0x001db5a8 size 412 */
int SAVE_SaveQuest(uint8_t *p) { (void)p; INOTIA_TODO("SAVE_SaveQuest"); return 0; }
/* 0x001db744 size 392 */
int SAVE_SaveEvent(uint8_t *p) { (void)p; INOTIA_TODO("SAVE_SaveEvent"); return 0; }
/* 0x001dbdb0 size 260 */
int SAVE_LoadPlayer(const uint8_t *p) { (void)p; INOTIA_TODO("SAVE_LoadPlayer"); return 0; }
/* 0x001dbeb4 size 304 */
int SAVE_LoadInventory(const uint8_t *p) { (void)p; INOTIA_TODO("SAVE_LoadInventory"); return 0; }
/* 0x001dbfe4 size 392 */
int SAVE_LoadQuest(const uint8_t *p) { (void)p; INOTIA_TODO("SAVE_LoadQuest"); return 0; }
/* 0x001dc16c size 556 */
int SAVE_LoadEvent(const uint8_t *p) { (void)p; INOTIA_TODO("SAVE_LoadEvent"); return 0; }
/* 0x001dc398 size 340 */
int SAVE_LoadETC(const uint8_t *p) { (void)p; INOTIA_TODO("SAVE_LoadETC"); return 0; }
