/* questreward.h - PORT: what a quest gives. The rows of QUESTREWARDBASE, the rewards
 * that offline play adds to them, and the window parts that show them before the quest
 * is done. Nothing here is in the original; all names are invented. */
#ifndef INOTIA_GAME_EVENT_QUESTREWARD_H
#define INOTIA_GAME_EVENT_QUESTREWARD_H

#include <stdint.h>

#include "game/data/tables.h"
#include "game/ui/control.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CHAR;

/* ---- the rewards -------------------------------------------------------------------- */

#define QUESTREWARD_MAX 8 /* for one class; there are at most three items and the money */

void QUESTREWARD_Create(void); /* once the tables are loaded */
/* What pChar can get, the money (ITEM_MONEY) included. Returns how many */
int  QUESTREWARD_GetRows(int nQuestID, const struct CHAR *pChar, const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX]);
int  QUESTREWARD_IsChoice(int nQuestID); /* only one of the rows is given, each as likely */
/* The same, but of a choice the one that chance picks now */
int  QUESTREWARD_Roll(int nQuestID, const struct CHAR *pChar, const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX]);
/* What the last QUESTREWARD_Roll gave for nQuestID, for the message at the end */
int  QUESTREWARD_GetGiven(int nQuestID, const struct CHAR *pChar,
                          const QUESTREWARDBASE_Record *apRow[QUESTREWARD_MAX]);

/* ---- UIQuestReward: the list in a window, and the box about one of its items -------- */

void    UIQuestReward_Create(ControlObject *pParent);
/* The box, above all other controls of the scene; x and y in the scene */
#define UIQUESTREWARD_DESC_WIDTH 0x199
void    UIQuestReward_CreateDesc(ControlObject *pBase);
void    UIQuestReward_SetDescPoint(int64_t x, int64_t y);
void    UIQuestReward_Destroy(void); /* before the controls are deleted */
int64_t UIQuestReward_SetQuest(int nQuestID); /* -1 for none. Returns the height of the list */
void    UIQuestReward_SetRect(int64_t x, int64_t y, int64_t nWidth); /* after SetQuest */
int     UIQuestReward_IsDescOn(void);
void    UIQuestReward_CloseDesc(void);
void    UIQuestReward_Process(void);
void    UIQuestReward_Draw(void);
void    UIQuestReward_DrawDesc(void); /* last */
/* Left and right choose an item, OK opens it. 1: the key is used up */
int     UIQuestReward_PressKey(void);
int     UIQuestReward_ReleaseKey(void);

#ifdef __cplusplus
}
#endif
#endif
