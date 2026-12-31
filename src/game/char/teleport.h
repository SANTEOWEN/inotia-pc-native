/* teleport.h - PORT: the Portal Scroll. Nothing of it is in the original.
 *
 * It takes the party to a village where the hero has been. Using it opens the list of these villages
 * (the scene CHOICE, uichoice.c); the scroll is used up when one is chosen. It does nothing where the
 * game cannot be saved: those are the rooms of bosses and of the story. Which villages the hero has
 * seen is in the save file. Merchandise dealers sell it (dealsystem.c). Where the story goes on far from
 * all these villages, it also takes the party back there (storyway.h).
 *
 * A circle of light (teleportart.h) shows below each member of the party, blue in towns and villages and
 * yellow everywhere else, and the light takes them away. In the village they come out of it again. */
#ifndef INOTIA_GAME_CHAR_TELEPORT_H
#define INOTIA_GAME_CHAR_TELEPORT_H

#include <stdint.h>

#include "game/char/char.h"
#include "game/sgl/sgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TELEPORT_VILLAGE_COUNT 10
#define TELEPORT_CHOICE_MAX    (TELEPORT_VILLAGE_COUNT + 2) /* the way back to the story, and "Stay here" */

/* ---- the item: a row of ours behind those of ITEMDATABASE */
void TELEPORT_Create(void);
void TELEPORT_Destroy(void);
int  TELEPORT_IsScroll(int nItemID);
int  TELEPORT_GetScrollID(void); /* -1: there is none */
/* The weapon scroll with yellow signs, in the first cell of a sheet like those of the items; NULL: no picture */
SGL_Texture *TELEPORT_GetIconSheet(void);

/* ---- the villages */
void     TELEPORT_Initialize(void); /* a new game: none */
void     TELEPORT_Process(void);    /* each frame of play: the hero is in this one */
unsigned TELEPORT_GetVisited(void); /* a bit for each */
void     TELEPORT_SetVisited(unsigned nVisited);
#define TELEPORT_SAVE_MAGIC 0x5054 /* "TP" */
int  TELEPORT_Save(uint8_t *p); /* returns the size */
void TELEPORT_Load(const uint8_t *pBlock); /* NULL: not in the file */

/* ---- using it */
void TELEPORT_Open(void);       /* the list, or a message that says why not */
int  TELEPORT_IsChoosing(void); /* the scene CHOICE shows the places */
int  TELEPORT_GetChoices(const char **pszText, const char **pszTitle); /* returns how many */
void TELEPORT_Choose(int nIndex); /* closes the list. One that is no village: stays */
void TELEPORT_Go(int nMapID, int nCX, int nCY, int nDirection); /* the circle, then the other map */

/* ---- the circle: GAMESTATE_MAPCHANGE begins with it */
int  TELEPORT_IsCasting(void);
void TELEPORT_ProcessCast(void);  /* instead of the frame of play: the world stands still */
void TELEPORT_OnMapChanged(void); /* the party is in the village */
void TELEPORT_Stop(void);         /* something else has begun */
int  TELEPORT_IsHidden(const CHAR *pChar); /* the light has taken this one */
void TELEPORT_Draw(int bFront);   /* what is behind the characters, or in front of them */

#ifdef __cplusplus
}
#endif
#endif
