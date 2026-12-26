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

#include "game/char/herolook.h"
#include "game/sys/heroname.h"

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

#define SAVE_SLOT_COUNT        6 /* PORT: 4 in the original */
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

struct CHAR;

/* SAVESLOT.nState (names invented) */
enum {
    SAVESLOT_EMPTY = 0,
    SAVESLOT_ERROR = 1, /* the file does not load; nError says why */
    SAVESLOT_USED  = 2
};

/* SAVESLOT.nError bits 0-2 (names invented) */
enum {
    SAVESLOT_ERROR_FILE    = 0,
    SAVESLOT_ERROR_DATA    = 1,
    SAVESLOT_ERROR_VERSION = 3,
    SAVESLOT_ERROR_HERO    = 6,
    SAVESLOT_ERROR_PARTY   = 7 /* + party index, cut to 3 bits */
};

/* What the slot list shows of a slot. 29 bytes, packed, in the original. */
typedef struct SAVESLOT {
    uint16_t     nMapID;   /* +0 */
    uint8_t      nState;   /* +2 SAVESLOT_* */
    uint8_t      nError;   /* +3 bits 0-2: SAVESLOT_ERROR_*, bits 3-5: slot */
    struct CHAR *pChar[3]; /* +4 the party, from CHARSYSTEM; NULL = none */
    uint8_t      nHero;    /* +0x1c index of the hero in pChar */
    uint8_t      bMaster;  /* PORT: Master Mode */
    char         szHeroName[HERONAME_SIZE]; /* PORT: "" is the name of the texts */
    uint8_t      aHeroStyle[HEROLOOK_STYLE_COUNT]; /* PORT: for the hero's portrait */
} SAVESLOT;

extern uint32_t SAVE_nVersion;
extern uint8_t  SAVE_nSlotNumber;
extern uint16_t SAVE_nMapID;
extern uint32_t SAVE_nBuildNumber;
extern int8_t   SAVE_nHeroMercenarySlot; /* mercenary slots; negative = none */
extern int8_t   SAVE_nPartyMercenarySlot[3];
extern int8_t   SAVE_nMainMercenarySlot;
extern int8_t   SAVE_nActiveMercenarySlot;
extern int8_t   SAVE_nLiveMercenarySlot;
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
int      SAVE_CheckRestoredSlots(void);
/* All slots in one buffer for the backup on the publisher's servers. PORT: these
 * are gone, so of SAVE_Merge, SAVE_UnMerge, SAVE_GetMergeData, SAVE_MergeDatInit,
 * SAVE_MergeDataDelete, SAVE_GetExtraInfo and their _v119 forms only this is left;
 * it reports that there is nothing to restore. */
int      SAVE_UnMerge(void);

/* The slot list */
void     SAVESLOT_Initialize(SAVESLOT *pSlot);
void     SAVESLOT_Unload(SAVESLOT *pSlot);
void     SAVE_RemoveTemporaryFiles(void); /* name invented */
void     SAVE_BackupUnreadableFile(int nSlot); /* name invented */
void     SAVE_CreateSaveSlot(void);
int      SAVE_LoadSaveSlot(unsigned nSlot, SAVESLOT *pSlot); /* 0 = nState is ERROR */
int      SAVE_CheckSaveSlot(void);
void     SAVE_DestroySaveSlot(void);
int      SAVE_IsValidSlotData(unsigned nSlot, const uint8_t *pData, int nSize);

/* Game data to and from the blocks (savegame.c). SAVE_Save* return the size,
 * SAVE_Load* 1 or 0. */
struct ITEM;
int  SAVE_SaveItem(uint8_t *p, const struct ITEM *pItem);
int  SAVE_LoadItem(const uint8_t *p, struct ITEM **ppItem, int *pnSize);
int  SAVE_SaveCharacter(uint8_t *p, struct CHAR *pChar);
int  SAVE_LoadCharacter(const uint8_t *p, struct CHAR *pChar);
/* nSlot: mercenary slot; bExperience: with what it earned while away */
struct CHAR *SAVE_LoadCharacterEx(int nSaveSlot, int nMercenarySlot);
struct CHAR *SAVE_LoadCharacterDirectEx(const uint8_t *pData, int nSlot, int bExperience);
struct CHAR *SAVE_LoadCharacterDirect(int nSaveSlot, int nMercenarySlot);
int  SAVE_LoadCharacterAll(void);
int  SAVE_SaveMercenarySlot(uint8_t *p);
int  SAVE_LoadMercenarySlot(const uint8_t *p);
int  SAVE_SavePlayer(uint8_t *p);
int  SAVE_SaveCharacterAll(uint8_t *p); /* -1 = failed */
int  SAVE_SaveInventory(uint8_t *p);
int  SAVE_SaveQuest(uint8_t *p);
int  SAVE_SaveEvent(uint8_t *p);
int  SAVE_SaveETC(uint8_t *p);
int  SAVE_LoadPlayer(const uint8_t *p);
int  SAVE_LoadInventory(const uint8_t *p);
int  SAVE_LoadQuest(const uint8_t *p);
int  SAVE_LoadEvent(const uint8_t *p);
int  SAVE_LoadETC(const uint8_t *p, int nBlockSize); /* PORT: the size */
int  SAVE_GetBlockSize(const uint8_t *pData, int nBlock); /* PORT */
void SAVE_ReviseCharacterLocation(struct CHAR *pChar);
int  SAVE_Load(void); /* the active slot, with its map */

#ifdef __cplusplus
}
#endif
#endif
