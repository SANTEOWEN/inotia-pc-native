/* mercenary.h - MERCENARYSYSTEM (the 21 places for the hero, the mercenaries
 * and the scenario characters) and MERCENARYGROUPSKILLSYSTEM (skills that work
 * as long as somebody who knows them is around). */
#ifndef INOTIA_GAME_CHAR_MERCENARY_H
#define INOTIA_GAME_CHAR_MERCENARY_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MERCENARYSYSTEM_SLOT_COUNT 21 /* 0 is the hero, the last three are not given to NPCs */

enum { /* MERCENARYSLOT.nFlags (names invented) */
    MERCENARYSLOT_USED   = 1,
    MERCENARYSLOT_FLAG_2 = 2, /* the hero and special NPCs */
    MERCENARYSLOT_FLAG_4 = 4  /* the place is open; PORT: offline, 1..18 are, it was 1..6 */
};

typedef struct MERCENARYSLOT { /* 0x14 bytes */
    uint8_t  nType;       /* +0 with nID: CHAR.nType and nID */
    uint8_t  nClass;      /* +1 */
    uint16_t nID;         /* +2 */
    int16_t  nMapID;      /* +4 where it is when it is not in the party */
    int16_t  nX;          /* +6 */
    int16_t  nY;          /* +8 */
    uint8_t  nDirection;  /* +0xa */
    uint8_t  nFlags;      /* +0xb MERCENARYSLOT_* */
    int16_t  nGroupSkill1; /* +0xc ACTDATABASE row, -1 none */
    int16_t  nGroupSkill2; /* +0xe */
    int32_t  nExperience; /* +0x10 earned while away, added on loading */
} MERCENARYSLOT;
CHAR_STATIC_ASSERT(sizeof(MERCENARYSLOT) == 0x14);

extern MERCENARYSLOT *MERCENARYSYSTEM_pSlotList;
extern int8_t         MERCENARYSYSTEM_nSlotCount;
extern uint64_t       MERCENARYGROUPSKILL_ui32LearnBits; /* 64 bits in spite of its name */

void MERCENARYSLOT_Initialize(MERCENARYSLOT *pSlot);
int  MERCENARYSYSTEM_Create(void);
void MERCENARYSYSTEM_Destroy(void);
void MERCENARYSYSTEM_Initialize(void);
void MERCENARYSYSTEM_OpenAll(void);
int  MERCENARYSYSTEM_Allocate(int nType); /* a free slot, -1 none */
void MERCENARYSYSTEM_Release(int nSlot);
int  MERCENARYSYSTEM_IsEmptyManagerSlot(void);
int  MERCENARYSYSTEM_Set(int nSlot, int nType, int nID, int nClass, const int16_t aGroupSkill[2]);
void MERCENARYSYSTEM_UpdateSkillLevel(CHAR *pChar, int nLevel);
int  MERCENARYSYSTEM_AddCharacter(CHAR *pChar);
int  MERCENARYSYSTEM_IncludeParty(CHAR *pChar);
int  MERCENARYSYSTEM_ExcludeParty(CHAR *pChar);
int  MERCENARYSYSTEM_SetLocation(CHAR *pChar, int nMapID, int nX, int nY);
void MERCENARYSYSTEM_AddExperience(CHAR *pDead);
void MERCENARYSYSTEM_AddExpFixed(int nExperience);
struct ITEM;
CHAR *MERCENARYSYSTEM_MakeMercenary(struct ITEM *pItem); /* pItem: a seal */
CHAR *MERCENARYSYSTEM_MakeScenarioMercenary(int nNPCID);
int  MERCENARYSYSTEM_CheckLevelForNextSkillLevel(CHAR *pChar, int nActID, int nLevel);

void MERCENARYGROUPSKILLSYSTEM_Initialize(void);
void MERCENARYGROUPSKILLSYSTEM_Create(void);
void MERCENARYGROUPSKILLSYSTEM_Destroy(void);
int  MERCENARYGROUPSKILLSYSTEM_GetSkillIndex(int nActID); /* MERCENARYGROUPSKILLBASE row, -1 none */
int  MERCENARYGROUPSKILLSYSTEM_Learn(void);
void MERCENARYGROUPSKILLSYSTEM_UpdateLearnBit(void);
int  MERCENARYGROUPSKILLSYSTEM_Remove(void);
int  MERCENARYGROUPSKILLSYSTEM_CheckCondition(int nActID, int nUnused);
int  MERCENARYGROUPSKILLSYSTEM_IsMercenaryGroupSkill(int nActID);

#ifdef __cplusplus
}
#endif
#endif
