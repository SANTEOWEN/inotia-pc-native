/* heroname.h - PORT: the name that the player gives the hero. The original has none; its
 * texts call the hero by a fixed name, in the spelling of each language. MEMORYTEXT hands
 * these texts out with the player's name instead. */
#ifndef INOTIA_GAME_SYS_HERONAME_H
#define INOTIA_GAME_SYS_HERONAME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HERONAME_MAX_CHARS 12
#define HERONAME_MAX_BYTES 24 /* so 8 of the letters that take 3 */
#define HERONAME_SIZE      (HERONAME_MAX_BYTES + 1)

/* Of the running game; "" is the name that the texts have */
void        HERONAME_Set(const char *szName);
void        HERONAME_Rename(const char *szName); /* while the game goes on: texts that are in use stay valid */
const char *HERONAME_Get(void);

/* What can be part of a name: letters that the fonts have, digits, and no sign that means
 * something in a text or a format */
int HERONAME_IsAllowed(uint32_t nCode);
/* The allowed characters of szIn, as many as fit; szOut: HERONAME_SIZE. bFinal: also no
 * blank at the end. */
void HERONAME_Clean(char *szOut, const char *szIn, int bFinal);

int HERONAME_IsIn(const char *szText); /* does the text have the original name */
/* The text with szName, cut to nSize; szName "" leaves it as it is. The size it needs,
 * with the 0 at its end; szOut may be NULL for only that. */
size_t HERONAME_Replace(char *szOut, size_t nSize, const char *szText, const char *szName);

/* A block of the save file: see SAVE_EXTRA_* in savegame.c */
int  HERONAME_Save(uint8_t *p); /* returns the size */
/* p: the block or NULL, a file of an older version: "" */
void HERONAME_Read(char *szOut, const uint8_t *p); /* szOut: HERONAME_SIZE */

#ifdef __cplusplus
}
#endif
#endif
