/* trial.h - PORT: the elemental trials, which the original does not have. A woman in a black cloak in
 * some places takes a party from level 55 on to an arena, for one of the thirteen elements (char/element.h):
 * ten waves of monsters, a boss in the fifth and in the tenth, each with a chest. What they leave puts the
 * element into a weapon at a Fusion Machine, and the chests hold points for its talents. Each
 * time the map is a new one (trialmap.h), and the monsters come for the party from all sides. All their blows are
 * magic, and nothing there gives experience. No potion works; the monsters leave red gems that heal. When all
 * have fallen, the one who fell last gets up where they came from with a little life, and the party has everything
 * it has found.
 *
 * The fights up to each boss may take TRIAL_TIME. After that she hunts the party down herself and kills each of them at a touch.
 *
 * She stands at TRIAL_STOPS places, from Ronarck Cliffs near Beacon Hill to Mist Village. A whole trial opens the
 * next place, and then there is none any more where it was; only the last place has them without end. Each trial is
 * harder than the one before.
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

enum { TRIALITEM_SHARD, TRIALITEM_CORE, TRIALITEM_RUNE }; /* of the monsters, of the bosses; one for all elements */
enum { TRIALMONSTER_FIRST, TRIALMONSTER_SECOND, TRIALMONSTER_BOSS1, TRIALMONSTER_BOSS2, TRIALMONSTER_COUNT };

int TRIAL_GetItemID(int nElement, int nItem); /* the row in ITEMDATABASE, -1 none */
int TRIAL_GetItemIcon(int nItemID);   /* TRIALICON_*, -1: not one of these */
int TRIAL_GetGemID(void);            /* the red gem that heals, -1 none */
struct SPR *TRIAL_GetDropSprite(int nItemID); /* the model on the ground, NULL: one of the original */
int TRIAL_GetMonsterID(int nElement, int nMonster); /* MONDATABASE */
int TRIAL_GetKeeperID(void);          /* NPCINFOBASE */
int TRIAL_GetQuestID(void);
int TRIAL_IsQuestLocked(int nQuestID); /* the hero is too young for it */

/* ---- the recipe ---- */
int TRIAL_GetRecipeElement(int nRecipe); /* -1: another recipe */
int TRIAL_MakeWeapon(ITEM *pItem, int nElement);

/* ---- her ---- */
void TRIAL_PrepareTalk(int nNPCID);
int  TRIAL_AddTasks(int nNPCID); /* 0: somebody else */
void TRIAL_ExeFunction(int nFuncID);
int  TRIAL_HasHub(int nNPCID);   /* the window with the elements comes first */
int  TRIAL_GetQuestMark(void);   /* 0 nothing, 1 she has a quest, 2 it is done */

/* ---- the places ---- */
#define TRIAL_STOPS 5
enum { TRIALSTOP_OPEN, TRIALSTOP_DONE, TRIALSTOP_LATER }; /* done: go on to the next; later: others come before */

int  TRIAL_GetStop(void);       /* the one that is open now, 0..TRIAL_STOPS - 1 */
int  TRIAL_GetStopState(void);  /* TRIALSTOP_* of the map where the party is */
int  TRIAL_GetStopMap(int nStop);
const char *TRIAL_GetStopName(int nStop);
const char *TRIAL_GetWayText(void); /* what she says where no trial is open */
int  TRIAL_GetDifficulty(void); /* 1 for the first trial */
void TRIAL_SetProgress(int nStop, int nDifficulty); /* for tests */
/* Between these two the sprites of a frame are black instead of purple */
void TRIAL_BeginCloak(const CHAR *pChar, int nPack, int nAnimation, int nFrame);
/* ... and the same for a monster of a trial that takes the colours of the element. 0: it does not */
int  TRIAL_BeginTint(const CHAR *pChar, int nPack, int nAnimation, int nFrame, int nPalette);
void TRIAL_EndCloak(void);
/* RGB565 for each colour of the ground, NULL: as it is */
const uint16_t *TRIAL_GetGroundTint(void);
int TRIAL_GetMapColor(int nMapID, int nColor); /* MAPCOLORBASE: nColor, or that of the trial */

/* ---- the arena ---- */
#define TRIAL_WAVES 10
#define TRIAL_LEVEL 55

/* Seconds that the fights may take: for the waves up to a boss, for all ten or for each wave. Ten waves with two
 * bosses are more than most parties can do in three minutes */
enum { TRIALTIME_BOSS, TRIALTIME_ALL, TRIALTIME_WAVE };
#define TRIAL_TIME    180
#define TRIAL_TIME_BY TRIALTIME_BOSS

int  TRIAL_IsOn(void);
const char *TRIAL_GetName(void); /* "Freeze trial", instead of the name of the map */
int  TRIAL_GetWave(void); /* 1..TRIAL_WAVES */
int  TRIAL_IsFighting(void); /* enemies of the wave are left */
int  TRIAL_GetLeft(void);    /* so many */
int  TRIAL_GetElement(void); /* of the trial that is on */
int  TRIAL_GetTimeLeft(void); /* seconds */
void TRIAL_SetTimeLeft(int nSeconds); /* for tests */
int  TRIAL_IsHunting(void); /* the time is up, and she comes */
int  TRIAL_GetBestWave(int nElement);
int  TRIAL_GetClears(int nElement);
void TRIAL_Start(int nElement);
void TRIAL_SetWave(int nWave); /* for tests: where TRIAL_Start begins */
void TRIAL_SetSeed(uint32_t nSeed); /* for tests: of the next map, 0 any */
void TRIAL_SetLook(int nLook, int nShape); /* for tests: of all maps from now on (triallook.h), -1 any */
void TRIAL_Leave(void);
int  TRIAL_IsTravelling(void); /* on the way in */
/* The file of the map for a party on its way in, MEM_Malloc; NULL: the map stays as it is */
uint8_t *TRIAL_BuildMap(int nMapID, const uint8_t *pMap, int nSize);
void TRIAL_OnMapLoad(void);
void TRIAL_Process(void); /* once a frame of the game */
void TRIAL_Draw(void);    /* the wave, on the screen */
void TRIAL_OnDie(CHAR *pChar);
int  TRIAL_RefusePotion(void);  /* 1: none works here, and it says so */
int  TRIAL_IsEnemy(const CHAR *pChar);  /* of the trial: it never gives up, and its blows are magic */
/* What one of these does that fights nobody: whom it begins to fight, NULL: it is on its way */
CHAR *TRIAL_Chase(CHAR *pChar);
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
