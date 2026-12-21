/* mem.h - MEM_*: the game's fixed-size heap and little-endian buffer access.
 *
 * MEM_Create grabs one pool (6..8 MiB) and a table of 0x1400 chain entries.
 * Allocations are first-fit inside the pool; used chains form a list sorted
 * by address (MEM_nChainUsed), free chain entries a free list
 * (MEM_nChainEmpty). The *_S readers/writers advance a cursor. */
#ifndef INOTIA_GAME_CORE_MEM_H
#define INOTIA_GAME_CORE_MEM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* One chain-table entry (24 bytes in the original). */
typedef struct MEMCHAIN {
    uint8_t *pAddress; /* block start, NULL when the entry is free */
    size_t   nSize;    /* requested size */
    int      nNext;    /* next entry index in the used/free list, -1 ends */
} MEMCHAIN;

#define MEM_CHAIN_COUNT 0x1400

extern int64_t   MEM_nChainsCount;
extern void     *MEM_nChainsMemID; /* CS_knlAlloc block (an id in the original) */
extern int64_t   MEM_nCurChainCnt;
extern int       MEM_nGapMemory;
extern void     *MEM_nPoolMemID;
extern size_t    MEM_nTotalPoolSize;
extern size_t    MEM_nUsedPoolSize;
extern uint8_t  *MEM_pBasePtr;
extern MEMCHAIN *MEM_pChainPool;
extern uint8_t  *MEM_pCurrentPool;
extern int       MEM_nChainEmpty;
extern int       MEM_nChainUsed;

void  *MEM_ReallocDouble(intptr_t nNeed, intptr_t *pnCapacity, void **ppData, intptr_t nElemSize,
                         intptr_t nReserve);
void   MEM_Create(void);
void   MEM_Destroy(void);
void  *MEM_Malloc(size_t nSize);
void   MEM_Free(void *p);
size_t MEM_GetFreeMemory(void);
size_t MEM_GetTotalPoolSize(void);
size_t MEM_GetUsedPoolSize(void);
int    MEM_GetChainCount(void);
int    MEM_GetChainEmpty(void);
int    MEM_GetChainUsed(void);
int    MEM_GetCurChainCnt(void);

int64_t  MEM_ReadInt64(const void *p);
int32_t  MEM_ReadInt32(const void *p);
int32_t  MEM_ReadInt24(const void *p);
int16_t  MEM_ReadInt16(const void *p);
int8_t   MEM_ReadInt8(const void *p);
uint64_t MEM_ReadUint64(const void *p);
uint32_t MEM_ReadUint32(const void *p);
uint32_t MEM_ReadUint24(const void *p);
uint16_t MEM_ReadUint16(const void *p);
uint8_t  MEM_ReadUint8(const void *p);

int64_t  MEM_ReadInt64_S(const uint8_t **pp);
int32_t  MEM_ReadInt32_S(const uint8_t **pp);
int32_t  MEM_Readint24_S(const uint8_t **pp);
int16_t  MEM_ReadInt16_S(const uint8_t **pp);
int8_t   MEM_ReadInt8_S(const uint8_t **pp);
uint64_t MEM_ReadUint64_S(const uint8_t **pp);
uint32_t MEM_ReadUint32_S(const uint8_t **pp);
uint32_t MEM_ReadUint24_S(const uint8_t **pp);
uint16_t MEM_ReadUint16_S(const uint8_t **pp);
uint8_t  MEM_ReadUint8_S(const uint8_t **pp);
void     MEM_Read_S(void *pDst, const uint8_t **pp, int nSize);
void     MEM_Skip_S(const uint8_t **pp, int nSize);

void MEM_WriteInt64(void *p, int64_t v);
void MEM_WriteInt32(void *p, int32_t v);
void MEM_WriteInt16(void *p, int16_t v);
void MEM_WriteInt8(void *p, int8_t v);
void MEM_WriteUint64(void *p, uint64_t v);
void MEM_WriteUint32(void *p, uint32_t v);
void MEM_WriteUint16(void *p, uint16_t v);
void MEM_WriteUint8(void *p, uint8_t v);
void MEM_WriteInt64_S(uint8_t **pp, int64_t v);
void MEM_WriteInt32_S(uint8_t **pp, int32_t v);
void MEM_WriteInt16_S(uint8_t **pp, int16_t v);
void MEM_WriteInt8_S(uint8_t **pp, int8_t v);
void MEM_WriteUint64_S(uint8_t **pp, uint64_t v);
void MEM_WriteUint32_S(uint8_t **pp, uint32_t v);
void MEM_WriteUint16_S(uint8_t **pp, uint16_t v);
void MEM_WriteUint8_S(uint8_t **pp, uint8_t v);
void MEM_Write_S(uint8_t **pp, const void *pSrc, int nSize);

#ifdef __cplusplus
}
#endif
#endif
