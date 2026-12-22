/* snasys.h - SNASYS_*: SNA sprite-pack cache (loading side).
 *
 * Packs live in i_pack.dat (FILEPACK). Entry nEntry of a pack is a global
 * index across the seven categories (docs/formats.md 3.1); SNASYS keeps one
 * SGRP per pack and category mapping entries to nodes of six shared SPOOLs,
 * loading on first use and evicting everything when a pool or the MEM heap
 * runs low. Drawing (SNASYS_Draw*) belongs to the renderer. */
#ifndef INOTIA_GAME_CORE_SNASYS_H
#define INOTIA_GAME_CORE_SNASYS_H

#include <stdint.h>

#include "game/core/spool.h"
#include "game/core/spr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SNASYS_PACK_MAX 14 /* groups per category (IMAGEFILEBASE rows - 1) */

/* Entry categories, in pack order. */
enum {
    SNASYS_CATEGORY_SPRITE = 0,
    SNASYS_CATEGORY_COSTUME,
    SNASYS_CATEGORY_FRAME,
    SNASYS_CATEGORY_ANIMATION,
    SNASYS_CATEGORY_MANI,
    SNASYS_CATEGORY_LIST,
    SNASYS_CATEGORY_PALETTE,
    SNASYS_CATEGORY_COUNT
};

/* SNASYS_GetOffset type bits */
enum {
    SNASYS_TYPE_SPRITE    = 0x01,
    SNASYS_TYPE_COSTUME   = 0x02,
    SNASYS_TYPE_FRAME     = 0x04,
    SNASYS_TYPE_ANIMATION = 0x08,
    SNASYS_TYPE_MANI      = 0x10,
    SNASYS_TYPE_PALETTE   = 0x40
};

#define SNASYS_PACK_HEADER_SIZE 18 /* u32 total + u16 counts[7] */
#define SNASYS_ENTRY_LZMA       0x800000 /* offset-table bit: entry is an LZMA blob */
#define SNASYS_ENTRY_OFFSET     0x7fffff
#define SNASYS_LOW_MEMORY       0x19000 /* evict when the MEM heap has less free */

extern SPOOL SNASYS_poolSprite;
extern SPOOL SNASYS_poolFrame;
extern SPOOL SNASYS_poolAnimation;
extern SPOOL SNASYS_poolCostume;
extern SPOOL SNASYS_poolPalette;
extern SPOOL SNASYS_poolMani;
extern SGRP  SNASYS_groupSprite[SNASYS_PACK_MAX];
extern SGRP  SNASYS_groupFrame[SNASYS_PACK_MAX];
extern SGRP  SNASYS_groupAnimation[SNASYS_PACK_MAX];
extern SGRP  SNASYS_groupCostume[SNASYS_PACK_MAX];
extern SGRP  SNASYS_groupPalette[SNASYS_PACK_MAX];
extern SGRP  SNASYS_groupMani[SNASYS_PACK_MAX];

void SNASYS_ReadObjectCountAll(int nPack, unsigned aCount[SNASYS_CATEGORY_COUNT]);
int  SNASYS_LoadSpriteListFromMemory(const uint8_t *pPack, SPR **ppList, int nFirst, int nCount);
int  SNASYS_LoadDataFromMemory(const uint8_t *pPack, int nEntry, uint8_t **ppData, int *pnSize,
                               uint8_t *pbAllocated);
void SNASYS_UnloadSpriteList(SPR **ppList, int nCount);
int  SNASYS_LoadSpriteList(int hFile, SPR **ppList, int nFirst, int nCount);
int  SNASYS_LoadData(int hFile, int nEntry, uint8_t **ppData, int *pnSize);
int  SNASYS_LoadPack(int nPack, int nEntry, uint8_t **ppData, int *pnSize);
const char *SNASYS_GetFileName(int nPack);
int  SNASYS_Create(void);
void SNASYS_Destroy(void);
void SNASYS_UnloadAllSprite(void);
void SNASYS_UnloadAllFrame(void);
void SNASYS_UnloadAllAnimation(void);
void SNASYS_UnloadAllCostume(void);
void SNASYS_UnloadAllPalette(void);
void SNASYS_UnloadAllMani(void);
void SNASYS_UnloadAll(void);
int  SNASYS_CreateGroupEx2(SGRP *pGroup, int nCount, int nBase);
void SNASYS_CreateGroup(int nPack);
int  SNASYS_LoadSprite(int nPack, int nEntry);
SPR *SNASYS_GetSprite(int nPack, int nEntry);
int  SNASYS_LoadFrame(int nPack, int nEntry);
SNAFRAME *SNASYS_GetFrame(int nPack, int nEntry);
int  SNASYS_LoadAnimation(int nPack, int nEntry);
SNAANI *SNASYS_GetAnimation(int nPack, int nEntry);
int  SNASYS_LoadCostume(int nPack, int nEntry);
COSTUME *SNASYS_GetCostume(int nPack, int nEntry);
int  SNASYS_LoadPalette(int nPack, int nEntry);
SNAPAL *SNASYS_GetPalette(int nPack, int nEntry);
int  SNASYS_LoadMani(int nPack, int nEntry);
MANI *SNASYS_GetMani(int nPack, int nEntry);
int  SNASYS_GetSpriteIDFromCostume(int nPack, int nCostume, int nPart, int nIndex);
uint16_t SNASYS_GetOffset(int nPack, int nType);
uint8_t  SNASYS_GetFrameSize(int nPack, int nAnimation);
uint16_t SNASYS_GetSpriteCount(int nPack);
void SNASYS_LoadAnimationResource(int nPack, int nAnimation);

#ifdef __cplusplus
}
#endif
#endif
