/* extraquest.h - PORT: a quest that the original does not have, "A Light in the Grass": Busybody Luna,
 * who asked for a review of the game, wants some slimes gone, and then the blue fairy stays with the
 * hero (fairy.h). Its rows come behind those of the tables when these are loaded, so the quest is like
 * any other everywhere else. All names are invented.
 *
 * In the save file it is one more state; files of older versions end before it and leave it at none. */
#ifndef INOTIA_GAME_EVENT_EXTRAQUEST_H
#define INOTIA_GAME_EVENT_EXTRAQUEST_H

#ifdef __cplusplus
extern "C" {
#endif

#define EXTRAQUEST_LUNA  651 /* NPCINFOBASE */
#define EXTRAQUEST_SLIME 101 /* MONDATABASE, "Slime": stands for all of them */
#define EXTRAQUEST_KILLS 8

/* Once the tables are loaded, and before anything has a state for each quest */
void EXTRAQUEST_Create(void);
void EXTRAQUEST_Destroy(void); /* the tables as they were */
int  EXTRAQUEST_GetID(void);   /* the row in QUESTINFOBASE, -1 without EXTRAQUEST_Create */

/* The monster that the rows of nQuestID want when nMonster was beaten: any slime counts */
int  EXTRAQUEST_GetTarget(int nQuestID, int nMonster);
int  EXTRAQUEST_GetFairy(int nQuestID); /* who joins at its end, FAIRY_NONE for the other quests */

#ifdef __cplusplus
}
#endif
#endif
