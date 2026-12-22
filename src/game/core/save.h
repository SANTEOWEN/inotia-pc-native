/* save.h - SAVE_*: slot files save<N>.dat. Source: /tmp/work/decomp_raw/src/SAVE.c.
 *
 * A slot file is an ENCRYPT_Process2 buffer (key: HubSave_GetKey()) in the
 * folder HubSave_GetFolderName(key), written through "<name>.tmp":
 *
 *   +0     8 bytes        not written by SAVE_Save (whatever MEM_Malloc left)
 *   +8     block table    SAVE_BLOCK_COUNT x { u16 offset from +8, u16 size }
 *   +0x24  blocks         information, player, characters, inventory,
 *                         quest, event, etc (SAVE_BLOCK_*)
 *   end    3-byte ENCRYPT trailer
 *
 * Information block (SAVE_SaveInformation): u8 slot, u32 connect count,
 * u64 create time, u64 save time, u32 app version (142), u32 build (20132),
 * u32 save version (5). All little-endian (MEM_Write*). */
#ifndef INOTIA_GAME_CORE_SAVE_H
#define INOTIA_GAME_CORE_SAVE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    SAVE_BLOCK_INFORMATION = 0,
    SAVE_BLOCK_PLAYER      = 1,
    SAVE_BLOCK_CHARACTER   = 2,
    SAVE_BLOCK_INVENTORY   = 3,
    SAVE_BLOCK_QUEST       = 4,
    SAVE_BLOCK_EVENT       = 5,
    SAVE_BLOCK_ETC         = 6,
    SAVE_BLOCK_COUNT       = 7
};

#define SAVE_SLOT_COUNT        4
#define SAVE_TABLE_OFFSET      8
#define SAVE_DATA_OFFSET       (SAVE_TABLE_OFFSET + SAVE_BLOCK_COUNT * 4)
#define SAVE_BUFFER_SIZE       0xa000
#define SAVE_MAX_DATA_SIZE     0x7ffd  /* SAVE_SaveDataAsNameAndKey limit */
#define SAVE_MAX_FILE_SIZE     0x8000
#define SAVE_MIN_SLOT_FILE     0x27    /* smallest valid save<N>.dat */
#define SAVE_INFORMATION_SIZE  33
#define SAVE_APP_VERSION       0x8e    /* 1.4.2 */
#define SAVE_BUILD_NUMBER      0x4ea4
#define SAVE_FORMAT_VERSION    5

/* One entry of SAVE_pSaveSlot (29 bytes); only byte 2 is known so far
 * (1 = back the file up instead of deleting it, SAVE_DeleteSlotFile). */
typedef struct SAVESLOT {
    uint8_t unk_0[2];
    uint8_t bBackup;
    uint8_t unk_3[26];
} SAVESLOT;

extern uint32_t SAVE_nVersion;
extern uint8_t  SAVE_nSlotNumber;
extern uint16_t SAVE_nMapID;
extern uint32_t SAVE_nBuildNumber;
extern uint8_t  SAVE_nHeroMercenarySlot;
extern uint8_t  SAVE_nPartyMercenarySlot[3];
extern uint8_t  SAVE_nMainMercenarySlot;
extern uint8_t  SAVE_nActiveMercenarySlot;
extern uint8_t  SAVE_nLiveMercenarySlot;
extern uint8_t  SAVE_bSaveFlag;
extern SAVESLOT SAVE_pSaveSlot[SAVE_SLOT_COUNT];
extern int64_t  g_SlotCreateTime[SAVE_SLOT_COUNT];
extern int64_t  g_SlotLatestSaveTime[SAVE_SLOT_COUNT];

uint8_t *SAVE_AllocateMemory(void);
void     SAVE_GetSaveFileName(int nSlot, char *szOut);
int      SAVE_LoadCharacterInfoBlock(const uint8_t *pData, unsigned nIndex, const uint8_t **ppBlock,
                                     unsigned *pnSize);
void     SAVE_LoadBlock(const uint8_t *pData, int nBlock, const uint8_t **ppBlock);
void     SAVE_SetBlockInfo(uint8_t *pTable, int nBlock, const uint8_t *pBlock, int nSize);
void     SAVE_SetCharacterBlockInfo(uint8_t *pTable, int nIndex, const uint8_t *pBlock, int nSize);
int      SAVE_Save(void);
int      SAVE_SaveInformation(uint8_t *p);
int      SAVE_LoadInformation(const uint8_t *p);
int      SAVE_IsValidInformation(unsigned nSlot);
int      SAVE_SaveData(int nSlot, uint8_t *pData, int nSize);
int      SAVE_LoadFile(void);
int      SAVE_LoadData(int nSlot, uint8_t **ppData, int *pnSize);
int      SAVE_SaveDataAsNameAndKey(const char *szName, uint8_t *pData, int nSize, const char *szKey);
int      SAVE_SaveDataAsKey(int nSlot, uint8_t *pData, int nSize, const char *szKey);
int      SAVE_LoadDataAsNameAndKey(const char *szName, uint8_t **ppData, int *pnSize, const char *szKey);
int      SAVE_LoadDataAsKey(int nSlot, uint8_t **ppData, int *pnSize, const char *szKey);
int      SAVE_ChangeKey(int nSlot, const char *szOldKey, const char *szNewKey);
void     SAVE_SetConnectCountFromBlock(uint8_t *pInformation, int64_t nCount);
uint32_t SAVE_GetConnectCountFromBlock(const uint8_t *pInformation);
int      SAVE_SetConnectCount(int nSlot, int nCount);
int      SAVE_GetConnectCount(int nSlot);
int      SAVE_IsExist(void);
int      SAVE_CheckFile(void);
void     SAVE_FileDelete(void);
void     SAVE_DeleteSlotFile(unsigned nSlot);
int      SAVE_IsOK(void);
void     SAVE_ProcessSave(void (*fpCallback)(intptr_t));
int      SAVE_IsSaveLocation(void);
SAVESLOT *SAVE_GetSaveSlot(unsigned nSlot);
int      SAVE_GetLastRestoreError(void);
uint32_t SAVE_GetLastRestoredSlotMask(void);

/* gameplay block (de)serialisers: not decompiled yet (need CHAR/ITEM/QUEST layouts) */
int SAVE_SavePlayer(uint8_t *p);
int SAVE_SaveCharacterAll(uint8_t *p);
int SAVE_SaveInventory(uint8_t *p);
int SAVE_SaveQuest(uint8_t *p);
int SAVE_SaveEvent(uint8_t *p);
int SAVE_LoadPlayer(const uint8_t *p);
int SAVE_LoadInventory(const uint8_t *p);
int SAVE_LoadQuest(const uint8_t *p);
int SAVE_LoadEvent(const uint8_t *p);
int SAVE_LoadETC(const uint8_t *p);

#ifdef __cplusplus
}
#endif
#endif
