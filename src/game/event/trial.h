/* trial.h - PORT: the elemental trial, which the original does not have. A woman in a black cloak in
 * Mist Village takes a party from level 80 on to an arena: ten waves of monsters, a boss in the fifth
 * and in the tenth, each with a chest. What they leave makes "Fire I" on a weapon at a Fusion Machine,
 * and the last chest holds a point for the talents of Fire (char/firetalent.h). Each
 * time the map is a new one (trialmap.h) and the monsters wait all over it. No potion works there; the
 * monsters leave red gems that heal. When all have fallen, the one who fell last gets up in the village
 * with a little life, and the party has everything it has found.
 *
 * Her rows, those of the monsters, the materials, the recipe and the quest come behind the rows of the
 * tables. All names are invented. */
#ifndef INOTIA_GAME_EVENT_TRIAL_H
#define INOTIA_GAME_EVENT_TRIAL_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/item/item.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- the rows, once the tables are loaded ---- */
void TRIAL_CreateItems(void); /* and the recipe */
void TRIAL_DestroyItems(void);
void TRIAL_CreateQuest(void); /* and the monsters */
void TRIAL_DestroyQuest(void);
void TRIAL_CreateKeeper(void); /* after the others */
void TRIAL_DestroyKeeper(void);

enum { TRIALITEM_EMBER, TRIALITEM_CORE, TRIALITEM_RUNE, TRIALITEM_COUNT };
enum { TRIALMONSTER_GHOST, TRIALMONSTER_CACTUS, TRIALMONSTER_BOSS1, TRIALMONSTER_BOSS2, TRIALMONSTER_WEAPON,
       TRIALMONSTER_COUNT };

int TRIAL_GetItemID(int nItem);       /* the row in ITEMDATABASE, -1 none */
int TRIAL_GetItemIcon(int nItemID);   /* TRIALICON_*, -1: not one of these */
int TRIAL_GetGemID(void);            /* the red gem that heals, -1 none */
struct SPR *TRIAL_GetDropSprite(int nItemID); /* the model on the ground, NULL: one of the original */
int TRIAL_GetMonsterID(int nMonster); /* MONDATABASE; the last one only stands for a thing that the quest counts */
int TRIAL_GetKeeperID(void);          /* NPCINFOBASE */
int TRIAL_GetQuestID(void);
int TRIAL_IsQuestLocked(int nQuestID); /* the hero is too young for it */

/* ---- the recipe ---- */
int TRIAL_IsRecipe(int nRecipe);
int  TRIAL_GetElement(const struct ITEM *pItem); /* the option (17..22), 0 none */
int TRIAL_HasElement(const ITEM *pItem);
int TRIAL_MakeWeapon(ITEM *pItem);

/* ---- her ---- */
void TRIAL_PrepareTalk(int nNPCID);
int  TRIAL_AddTasks(int nNPCID); /* 0: somebody else */
void TRIAL_ExeFunction(int nFuncID);
/* Between these two the sprites of a frame are black instead of purple */
void TRIAL_BeginCloak(const CHAR *pChar, int nPack, int nAnimation, int nFrame);
void TRIAL_EndCloak(void);

/* ---- the arena ---- */
#define TRIAL_WAVES 10
#define TRIAL_LEVEL 80

int  TRIAL_IsOn(void);
int  TRIAL_GetWave(void); /* 1..TRIAL_WAVES */
int  TRIAL_IsFighting(void); /* enemies of the wave are left */
int  TRIAL_GetLeft(void);    /* so many */
void TRIAL_Start(void);
void TRIAL_SetWave(int nWave); /* for tests: where TRIAL_Start begins */
void TRIAL_SetSeed(uint32_t nSeed); /* for tests: of the next map, 0 any */
void TRIAL_Leave(void);
int  TRIAL_IsTravelling(void); /* on the way in */
/* The file of the map for a party on its way in, MEM_Malloc; NULL: the map stays as it is */
uint8_t *TRIAL_BuildMap(int nMapID, const uint8_t *pMap, int nSize);
void TRIAL_OnMapLoad(void);
void TRIAL_Process(void); /* once a frame of the game */
void TRIAL_Draw(void);    /* the wave, on the screen */
void TRIAL_OnDie(CHAR *pChar);
int  TRIAL_RefusePotion(void);  /* 1: none works here, and it says so */
int  TRIAL_IsMarked(const CHAR *pChar); /* a monster that the small map shows */
int  TRIAL_OnWipeout(CHAR *pChar);      /* 1: no window of the usual kind */
int  TRIAL_OpenChest(const CHAR *pBox); /* 0: a usual one */

void TRIAL_Initialize(void); /* a new game */
#define TRIAL_SAVE_MAGIC 0x4c54 /* "TL" */
int  TRIAL_Save(uint8_t *p);
void TRIAL_Load(const uint8_t *pBlock); /* NULL: an older save */

#ifdef __cplusplus
}
#endif
#endif
