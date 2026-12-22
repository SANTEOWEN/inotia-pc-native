/* snasys.c - SNASYS_*: pack loading and the entry cache (no drawing). */
#include "game/core/snasys.h"

#include <stdio.h>
#include <string.h>

#include "game/core/core_extern.h"
#include "game/core/file.h"
#include "game/core/filepack.h"
#include "game/core/lzma.h"
#include "game/core/mem.h"
#include "game/draw/snasys_draw.h"

SPOOL SNASYS_poolSprite;
SPOOL SNASYS_poolFrame;
SPOOL SNASYS_poolAnimation;
SPOOL SNASYS_poolCostume;
SPOOL SNASYS_poolPalette;
SPOOL SNASYS_poolMani;
SGRP  SNASYS_groupSprite[SNASYS_PACK_MAX];
SGRP  SNASYS_groupFrame[SNASYS_PACK_MAX];
SGRP  SNASYS_groupAnimation[SNASYS_PACK_MAX];
SGRP  SNASYS_groupCostume[SNASYS_PACK_MAX];
SGRP  SNASYS_groupPalette[SNASYS_PACK_MAX];
SGRP  SNASYS_groupMani[SNASYS_PACK_MAX];

/* Entry parser of a pool: fills the node from the decoded entry. */
typedef int (*SNASYS_CreateProc)(void *pNode, const uint8_t *pData, int nSize);

static int SNASYS_IsMemoryLow(void)
{
    return MEM_GetFreeMemory() < SNASYS_LOW_MEMORY || MEM_GetChainEmpty() == -1;
}

static int SNASYS_CreateSprite(void *pNode, const uint8_t *pData, int nSize)
{
    return SPR_Create((SPR *)pNode, pData, nSize);
}
static int SNASYS_CreateFrame(void *pNode, const uint8_t *pData, int nSize)
{
    (void)nSize;
    return SNAFRAME_Create((SNAFRAME *)pNode, pData);
}
static int SNASYS_CreateAnimation(void *pNode, const uint8_t *pData, int nSize)
{
    (void)nSize;
    return SNAANI_Create((SNAANI *)pNode, pData);
}
static int SNASYS_CreateCostume(void *pNode, const uint8_t *pData, int nSize)
{
    (void)nSize;
    return COSTUME_Create((COSTUME *)pNode, pData);
}
static int SNASYS_CreatePalette(void *pNode, const uint8_t *pData, int nSize)
{
    (void)nSize;
    return SNAPAL_Create((SNAPAL *)pNode, pData);
}
static int SNASYS_CreateMani(void *pNode, const uint8_t *pData, int nSize)
{
    (void)nSize;
    return MANI_Create((MANI *)pNode, pData);
}

/* The body of the six SNASYS_Load<type> functions: takes a pool node
 * (evicting the pool when it is full), reads the entry from i_pack.dat and
 * parses it. Returns the node index or SPOOL_INVALID_INDEX. */
static int SNASYS_LoadEntry(SPOOL *pPool, void (*procUnloadAll)(void), SNASYS_CreateProc procCreate,
                            int nPack, int nEntry)
{
    uint8_t *pData;
    int nSize;
    int nIndex;

    if (SNASYS_IsMemoryLow())
        SNASYS_UnloadAllSprite(); /* every type evicts the sprites here */
    nIndex = SPOOL_AllocateIndex(pPool);
    if (nIndex == SPOOL_INVALID_INDEX) {
        procUnloadAll();
        nIndex = SPOOL_AllocateIndex(pPool);
        if (nIndex == SPOOL_INVALID_INDEX)
            return SPOOL_INVALID_INDEX;
    }
    if (SNASYS_LoadPack(nPack, nEntry, &pData, &nSize)) {
        int bCreated = procCreate(SPOOL_AccessNode(pPool, nIndex), pData, nSize);
        MEM_Free(pData);
        if (bCreated)
            return nIndex;
    }
    SPOOL_SetUsedOff(pPool, nIndex);
    return SPOOL_INVALID_INDEX;
}

/* The body of the SNASYS_Get<type> functions: the cached node of entry
 * nEntry of pack nPack, loading it on first use. */
static void *SNASYS_GetEntry(SGRP *pGroup, SPOOL *pPool, int (*procLoad)(int, int), int nPack,
                             int nEntry)
{
    int nSlot = nEntry - pGroup->nBase;
    int nIndex = SGRP_GetPoolIndex(pGroup, nSlot);

    if (nIndex < 0) {
        nIndex = procLoad(nPack, nEntry);
        if (nIndex == SPOOL_INVALID_INDEX)
            return NULL;
        /* PORT: the original stored the index even for an nSlot outside the
         * group (a heap overwrite); the port only skips that store. */
        if (nSlot >= 0 && nSlot < pGroup->nCount)
            pGroup->pIndex[nSlot] = (int16_t)nIndex;
    }
    return SPOOL_AccessNode(pPool, nIndex);
}

/* 0x001ea0cc size 164 */
void SNASYS_ReadObjectCountAll(int nPack, unsigned aCount[SNASYS_CATEGORY_COUNT])
{
    int i;

    FILEPACK_Seek(nPack, 4, SEEK_SET);
    for (i = 0; i < SNASYS_CATEGORY_COUNT; i++)
        aCount[i] = FILE_ReadUint16(FILEPACK_hFile);
}

/* 0x001ea170 size 424
 * Parses nCount sprites starting at entry nFirst of a pack held in memory
 * into a new SPR array. */
int SNASYS_LoadSpriteListFromMemory(const uint8_t *pPack, SPR **ppList, int nFirst, int nCount)
{
    uint8_t *pData = NULL;
    uint8_t bAllocated = 0;
    int nSize;
    SPR *pList;
    int i;

    if (SNASYS_IsMemoryLow())
        SNASYS_UnloadAll();
    pList = (SPR *)MEM_Malloc((size_t)nCount * sizeof(SPR));
    if (pList == NULL)
        return 0;
    for (i = 0; i < nCount; i++)
        SPR_Initialize(&pList[i]);
    for (i = 0; i < nCount; i++) {
        if (!SNASYS_LoadDataFromMemory(pPack, nFirst + i, &pData, &nSize, &bAllocated)
            || !SPR_Create(&pList[i], pData, nSize)) {
            /* PORT: the original also freed pData when it pointed into the
             * pack (a stored entry); only free decoded copies. */
            if (pData != NULL && bAllocated)
                MEM_Free(pData);
            for (i = 0; i < nCount; i++)
                SPR_Destroy(&pList[i]);
            MEM_Free(pList);
            return 0;
        }
        if (pData != NULL && bAllocated) {
            MEM_Free(pData);
            pData = NULL;
        }
    }
    *ppList = pList;
    return 1;
}

/* 0x001ea318 size 284
 * Entry nEntry of an in-memory pack: points into the pack for stored
 * entries, decodes LZMA entries into a new MEM block (*pbAllocated = 1). */
int SNASYS_LoadDataFromMemory(const uint8_t *pPack, int nEntry, uint8_t **ppData, int *pnSize,
                              uint8_t *pbAllocated)
{
    const uint8_t *p = pPack;
    uint32_t nStart;
    uint32_t nEnd;
    uint8_t *pDecoded;
    int nTotal;
    int nSize;

    nTotal = (int)MEM_ReadUint32_S(&p);
    if (nEntry < 0 || nEntry >= nTotal)
        return 0;
    MEM_Skip_S(&p, nEntry * 3 + SNASYS_PACK_HEADER_SIZE - 4);
    nStart = MEM_ReadUint24_S(&p);
    nEnd = MEM_ReadUint24_S(&p);
    nSize = (int)((nEnd & SNASYS_ENTRY_OFFSET) - (nStart & SNASYS_ENTRY_OFFSET));
    p = pPack + (nStart & SNASYS_ENTRY_OFFSET);
    if (!(nStart & SNASYS_ENTRY_LZMA)) {
        *pbAllocated = 0;
        *ppData = (uint8_t *)p;
    } else {
        if (!LZMA_Decode(p, nSize, &pDecoded, &nSize))
            return 0;
        *pbAllocated = 1;
        *ppData = pDecoded;
    }
    *pnSize = nSize;
    return 1;
}

/* 0x001ea434 size 92 */
void SNASYS_UnloadSpriteList(SPR **ppList, int nCount)
{
    int i;

    if (ppList == NULL)
        return;
    for (i = 0; i < nCount; i++)
        SPR_Destroy(&(*ppList)[i]);
    MEM_Free(*ppList);
    *ppList = NULL;
}

/* 0x001ea490 size 348
 * Like SNASYS_LoadSpriteListFromMemory, reading a pack file in the private
 * dir. */
int SNASYS_LoadSpriteList(int hFile, SPR **ppList, int nFirst, int nCount)
{
    uint8_t *pData = NULL;
    int nSize;
    SPR *pList;
    int i;

    pList = (SPR *)MEM_Malloc((size_t)nCount * sizeof(SPR));
    if (pList == NULL)
        return 0;
    for (i = 0; i < nCount; i++)
        SPR_Initialize(&pList[i]);
    for (i = 0; i < nCount; i++) {
        if (!SNASYS_LoadData(hFile, nFirst + i, &pData, &nSize)
            || !SPR_Create(&pList[i], pData, nSize)) {
            if (pData != NULL)
                MEM_Free(pData);
            for (i = 0; i < nCount; i++)
                SPR_Destroy(&pList[i]);
            MEM_Free(pList);
            return 0;
        }
        MEM_Free(pData);
        pData = NULL;
    }
    *ppList = pList;
    return 1;
}

/* 0x001ea5ec size 316
 * Entry nEntry of a pack file opened with FILE_Open (the pack starts at 0),
 * read into a new MEM block and LZMA-decoded if needed. */
int SNASYS_LoadData(int hFile, int nEntry, uint8_t **ppData, int *pnSize)
{
    uint32_t nStart;
    uint32_t nEnd;
    uint8_t *pData;
    uint8_t *pDecoded;
    int nSize;

    FILE_Seek(hFile, 0, SEEK_SET);
    if (nEntry < 0 || nEntry >= (int)FILE_ReadUint32(hFile))
        return 0;
    FILE_Seek(hFile, nEntry * 3 + SNASYS_PACK_HEADER_SIZE - 4, SEEK_CUR);
    nStart = FILE_ReadUint24(hFile);
    nEnd = FILE_ReadUint24(hFile);
    nSize = (int)((nEnd & SNASYS_ENTRY_OFFSET) - (nStart & SNASYS_ENTRY_OFFSET));
    FILE_Seek(hFile, (int)(nStart & SNASYS_ENTRY_OFFSET), SEEK_SET);
    pData = (uint8_t *)MEM_Malloc((size_t)nSize);
    if (pData == NULL)
        return 0;
    FILE_Read(hFile, pData, nSize);
    if (nStart & SNASYS_ENTRY_LZMA) {
        int bDecoded = LZMA_Decode(pData, nSize, &pDecoded, &nSize);
        MEM_Free(pData);
        if (!bDecoded)
            return 0;
        pData = pDecoded;
    }
    *ppData = pData;
    *pnSize = nSize;
    return 1;
}

/* 0x001ea728 size 328
 * Entry nEntry of installed pack nPack (i_pack.dat), as SNASYS_LoadData. */
int SNASYS_LoadPack(int nPack, int nEntry, uint8_t **ppData, int *pnSize)
{
    int hFile = FILEPACK_hFile;
    uint32_t nStart;
    uint32_t nEnd;
    uint8_t *pData;
    uint8_t *pDecoded;
    int nSize;

    FILEPACK_Seek(nPack, 0, SEEK_SET);
    if (nEntry < 0 || nEntry >= (int)FILE_ReadUint32(hFile))
        return 0;
    FILEPACK_Seek(nPack, nEntry * 3 + SNASYS_PACK_HEADER_SIZE - 4, SEEK_CUR);
    nStart = FILE_ReadUint24(hFile);
    nEnd = FILE_ReadUint24(hFile);
    nSize = (int)((nEnd & SNASYS_ENTRY_OFFSET) - (nStart & SNASYS_ENTRY_OFFSET));
    FILEPACK_Seek(nPack, (int)(nStart & SNASYS_ENTRY_OFFSET), SEEK_SET);
    pData = (uint8_t *)MEM_Malloc((size_t)nSize);
    if (pData == NULL)
        return 0;
    FILE_Read(hFile, pData, nSize);
    if (nStart & SNASYS_ENTRY_LZMA) {
        int bDecoded = LZMA_Decode(pData, nSize, &pDecoded, &nSize);
        MEM_Free(pData);
        if (!bDecoded)
            return 0;
        pData = pDecoded;
    }
    *ppData = pData;
    *pnSize = nSize;
    return 1;
}

/* 0x001ea870 size 88 */
const char *SNASYS_GetFileName(int nPack)
{
    if (nPack < 0 || nPack >= IMAGEFILEBASE_nRecordCount)
        return NULL;
    return MEMORYTEXT_GetText_E(IMAGEFILEBASE_GET(nPack)->nFileNameExpr);
}

/* 0x001ea8c8 size 316 */
int SNASYS_Create(void)
{
    if (!SPOOL_Create(&SNASYS_poolSprite, 0x200, sizeof(SPR)))
        return 0;
    SNASYS_poolSprite.procDestroy = SPOOL_PROC(SPR_Destroy);
    SNASYS_poolSprite.procInitialize = SPOOL_PROC(SPR_Initialize);
    if (!SPOOL_Create(&SNASYS_poolFrame, 0x200, sizeof(SNAFRAME)))
        return 0;
    SNASYS_poolFrame.procDestroy = SPOOL_PROC(SNAFRAME_Destroy);
    SNASYS_poolFrame.procInitialize = NULL;
    if (!SPOOL_Create(&SNASYS_poolAnimation, 0x100, sizeof(SNAANI)))
        return 0;
    SNASYS_poolAnimation.procDestroy = SPOOL_PROC(SNAANI_Destroy);
    SNASYS_poolAnimation.procInitialize = NULL;
    if (!SPOOL_Create(&SNASYS_poolCostume, 0x40, sizeof(COSTUME)))
        return 0;
    SNASYS_poolCostume.procDestroy = SPOOL_PROC(COSTUME_Destroy);
    SNASYS_poolCostume.procInitialize = NULL;
    if (!SPOOL_Create(&SNASYS_poolPalette, 0x20, sizeof(SNAPAL)))
        return 0;
    SNASYS_poolPalette.procDestroy = SPOOL_PROC(SNAPAL_Destroy);
    SNASYS_poolPalette.procInitialize = SPOOL_PROC(SNAPAL_Initialize);
    if (!SPOOL_Create(&SNASYS_poolMani, 0x10, sizeof(MANI)))
        return 0;
    SNASYS_poolMani.procDestroy = SPOOL_PROC(MANI_Destroy);
    SNASYS_poolMani.procInitialize = NULL;
    return 1;
}

/* 0x001eaa04 size 252 */
void SNASYS_Destroy(void)
{
    int i;

    SNASYS_UnloadAll();
    for (i = 0; i < SNASYS_PACK_MAX; i++) {
        SGRP_Destroy(&SNASYS_groupSprite[i]);
        SGRP_Destroy(&SNASYS_groupFrame[i]);
        SGRP_Destroy(&SNASYS_groupAnimation[i]);
        SGRP_Destroy(&SNASYS_groupCostume[i]);
        SGRP_Destroy(&SNASYS_groupPalette[i]);
        SGRP_Destroy(&SNASYS_groupMani[i]);
    }
    SPOOL_Destroy(&SNASYS_poolSprite);
    SPOOL_Destroy(&SNASYS_poolFrame);
    SPOOL_Destroy(&SNASYS_poolAnimation);
    SPOOL_Destroy(&SNASYS_poolCostume);
    SPOOL_Destroy(&SNASYS_poolPalette);
    SPOOL_Destroy(&SNASYS_poolMani);
}

/* Frees every node of a pool and forgets them in all packs' groups. */
static void SNASYS_UnloadPool(SPOOL *pPool, SGRP aGroup[SNASYS_PACK_MAX])
{
    int i;

    SPOOL_FreeAll(pPool);
    for (i = 0; i < SNASYS_PACK_MAX; i++)
        SGRP_SetEmptyAll(&aGroup[i]);
}

/* 0x001eab00 size 152 */
void SNASYS_UnloadAllSprite(void) { SNASYS_UnloadPool(&SNASYS_poolSprite, SNASYS_groupSprite); }

/* 0x001eab98 size 152 */
void SNASYS_UnloadAllFrame(void) { SNASYS_UnloadPool(&SNASYS_poolFrame, SNASYS_groupFrame); }

/* 0x001eac30 size 152 */
void SNASYS_UnloadAllAnimation(void)
{
    SNASYS_UnloadPool(&SNASYS_poolAnimation, SNASYS_groupAnimation);
}

/* 0x001eacc8 size 152 */
void SNASYS_UnloadAllCostume(void) { SNASYS_UnloadPool(&SNASYS_poolCostume, SNASYS_groupCostume); }

/* 0x001ead60 size 152 */
void SNASYS_UnloadAllPalette(void) { SNASYS_UnloadPool(&SNASYS_poolPalette, SNASYS_groupPalette); }

/* 0x001eadf8 size 152 */
void SNASYS_UnloadAllMani(void) { SNASYS_UnloadPool(&SNASYS_poolMani, SNASYS_groupMani); }

/* 0x001eae90 size 36 */
void SNASYS_UnloadAll(void)
{
    SNASYS_UnloadAllSprite();
    SNASYS_UnloadAllFrame();
    SNASYS_UnloadAllAnimation();
    SNASYS_UnloadAllCostume();
    SNASYS_UnloadAllPalette();
    SNASYS_UnloadAllMani();
}

/* 0x001eaeb4 size 32 */
int SNASYS_CreateGroupEx2(SGRP *pGroup, int nCount, int nBase)
{
    if (pGroup == NULL || pGroup->pIndex != NULL)
        return 0;
    pGroup->nCount = (uint16_t)nCount;
    pGroup->nBase = (uint16_t)nBase;
    return SGRP_Create(pGroup);
}

/* Sets up a group that has none yet. */
static void SNASYS_InitGroup(SGRP *pGroup, uint16_t nCount, uint16_t nBase)
{
    if (pGroup->pIndex != NULL)
        return;
    pGroup->nCount = nCount;
    pGroup->nBase = nBase;
    SGRP_Create(pGroup);
}

/* 0x001eaed4 size 428
 * Creates the six groups of pack nPack from its category counts. */
void SNASYS_CreateGroup(int nPack)
{
    uint16_t nSprite, nCostume, nFrame, nAnimation, nMani, nList, nPalette;
    uint16_t nBase;

    FILEPACK_Seek(nPack, 4, SEEK_SET);
    nSprite = FILE_ReadUint16(FILEPACK_hFile);
    nCostume = FILE_ReadUint16(FILEPACK_hFile);
    nFrame = FILE_ReadUint16(FILEPACK_hFile);
    nAnimation = FILE_ReadUint16(FILEPACK_hFile);
    nMani = FILE_ReadUint16(FILEPACK_hFile);
    nList = FILE_ReadUint16(FILEPACK_hFile);
    nPalette = FILE_ReadUint16(FILEPACK_hFile);

    nBase = 0;
    SNASYS_InitGroup(&SNASYS_groupSprite[nPack], nSprite, nBase);
    nBase += nSprite;
    SNASYS_InitGroup(&SNASYS_groupCostume[nPack], nCostume, nBase);
    nBase += nCostume;
    SNASYS_InitGroup(&SNASYS_groupFrame[nPack], nFrame, nBase);
    nBase += nFrame;
    SNASYS_InitGroup(&SNASYS_groupAnimation[nPack], nAnimation, nBase);
    nBase += nAnimation;
    SNASYS_InitGroup(&SNASYS_groupMani[nPack], nMani, nBase);
    nBase += nMani + nList; /* lists have no group */
    SNASYS_InitGroup(&SNASYS_groupPalette[nPack], nPalette, nBase);
}

/* 0x001eb080 size 260 */
int SNASYS_LoadSprite(int nPack, int nEntry)
{
    return SNASYS_LoadEntry(&SNASYS_poolSprite, SNASYS_UnloadAllSprite, SNASYS_CreateSprite,
                            nPack, nEntry);
}

/* 0x001eb184 size 136 */
SPR *SNASYS_GetSprite(int nPack, int nEntry)
{
    return (SPR *)SNASYS_GetEntry(&SNASYS_groupSprite[nPack], &SNASYS_poolSprite,
                                  SNASYS_LoadSprite, nPack, nEntry);
}

/* 0x001eb20c size 256 */
int SNASYS_LoadFrame(int nPack, int nEntry)
{
    return SNASYS_LoadEntry(&SNASYS_poolFrame, SNASYS_UnloadAllFrame, SNASYS_CreateFrame, nPack,
                            nEntry);
}

/* 0x001eb30c size 136 */
SNAFRAME *SNASYS_GetFrame(int nPack, int nEntry)
{
    return (SNAFRAME *)SNASYS_GetEntry(&SNASYS_groupFrame[nPack], &SNASYS_poolFrame,
                                       SNASYS_LoadFrame, nPack, nEntry);
}

/* 0x001eb394 size 256 */
int SNASYS_LoadAnimation(int nPack, int nEntry)
{
    return SNASYS_LoadEntry(&SNASYS_poolAnimation, SNASYS_UnloadAllAnimation,
                            SNASYS_CreateAnimation, nPack, nEntry);
}

/* 0x001eb494 size 136 */
SNAANI *SNASYS_GetAnimation(int nPack, int nEntry)
{
    return (SNAANI *)SNASYS_GetEntry(&SNASYS_groupAnimation[nPack], &SNASYS_poolAnimation,
                                     SNASYS_LoadAnimation, nPack, nEntry);
}

/* 0x001ec30c size 256 */
int SNASYS_LoadCostume(int nPack, int nEntry)
{
    return SNASYS_LoadEntry(&SNASYS_poolCostume, SNASYS_UnloadAllCostume, SNASYS_CreateCostume,
                            nPack, nEntry);
}

/* 0x001ec40c size 136 */
COSTUME *SNASYS_GetCostume(int nPack, int nEntry)
{
    return (COSTUME *)SNASYS_GetEntry(&SNASYS_groupCostume[nPack], &SNASYS_poolCostume,
                                      SNASYS_LoadCostume, nPack, nEntry);
}

/* 0x001ec494 size 256 */
int SNASYS_LoadPalette(int nPack, int nEntry)
{
    return SNASYS_LoadEntry(&SNASYS_poolPalette, SNASYS_UnloadAllPalette, SNASYS_CreatePalette,
                            nPack, nEntry);
}

/* 0x001ebe3c size 136 */
SNAPAL *SNASYS_GetPalette(int nPack, int nEntry)
{
    return (SNAPAL *)SNASYS_GetEntry(&SNASYS_groupPalette[nPack], &SNASYS_poolPalette,
                                     SNASYS_LoadPalette, nPack, nEntry);
}

/* 0x001ec858 size 256 */
int SNASYS_LoadMani(int nPack, int nEntry)
{
    return SNASYS_LoadEntry(&SNASYS_poolMani, SNASYS_UnloadAllMani, SNASYS_CreateMani, nPack,
                            nEntry);
}

/* 0x001ec958 size 136 */
MANI *SNASYS_GetMani(int nPack, int nEntry)
{
    return (MANI *)SNASYS_GetEntry(&SNASYS_groupMani[nPack], &SNASYS_poolMani, SNASYS_LoadMani,
                                   nPack, nEntry);
}

/* 0x001ec594 size 212
 * Sprite id nIndex of part nPart of costume nCostume, -1 if out of range. */
int SNASYS_GetSpriteIDFromCostume(int nPack, int nCostume, int nPart, int nIndex)
{
    COSTUME *pCostume = SNASYS_GetCostume(nPack, nCostume);
    COSTUMEPARTS *pParts;

    if (nPart < 0 || pCostume == NULL || nPart >= pCostume->nParts)
        return -1;
    pParts = COSTUME_GetParts(pCostume, nPart);
    if (nIndex < 0 || pParts == NULL || nIndex >= pParts->nSprites)
        return -1;
    return COSTUMEPARTS_GetSpriteID(pParts, nIndex);
}

/* 0x001ec668 size 144
 * First global entry index of a category (SNASYS_TYPE_*) in pack nPack. */
uint16_t SNASYS_GetOffset(int nPack, int nType)
{
    const SGRP *aGroup;

    switch (nType) {
    case SNASYS_TYPE_SPRITE:    aGroup = SNASYS_groupSprite; break;
    case SNASYS_TYPE_COSTUME:   aGroup = SNASYS_groupCostume; break;
    case SNASYS_TYPE_FRAME:     aGroup = SNASYS_groupFrame; break;
    case SNASYS_TYPE_ANIMATION: aGroup = SNASYS_groupAnimation; break;
    case SNASYS_TYPE_MANI:      aGroup = SNASYS_groupMani; break;
    case SNASYS_TYPE_PALETTE:   aGroup = SNASYS_groupPalette; break;
    default:                    return 0;
    }
    return aGroup[nPack].nBase;
}

/* 0x001ec6f8 size 148
 * Number of frames of animation nAnimation. */
uint8_t SNASYS_GetFrameSize(int nPack, int nAnimation)
{
    SNAANI *pAni;

    if (nAnimation < 0)
        return 0;
    pAni = SNASYS_GetAnimation(nPack, nAnimation);
    return pAni != NULL ? pAni->nFrames : 0;
}

/* 0x001ec78c size 20 */
uint16_t SNASYS_GetSpriteCount(int nPack)
{
    return SNASYS_groupSprite[nPack].nCount;
}

/* 0x001ec7a0 size 184
 * Preloads every frame of an animation by drawing it off screen. */
void SNASYS_LoadAnimationResource(int nPack, int nAnimation)
{
    SNAANI *pAni;
    int nFrames;
    int i;

    if (nAnimation < 0)
        return;
    pAni = SNASYS_GetAnimation(nPack, nAnimation);
    if (pAni == NULL)
        return;
    nFrames = pAni->nFrames; /* drawing may evict pAni */
    for (i = 0; i < nFrames; i++)
        SNASYS_DrawAnimationAsPaletteID(nPack, nAnimation, i, -100, -100, 0, -1);
}
