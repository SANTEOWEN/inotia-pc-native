/* skillreset.h - PORT: the hero's skill points back for money. The original sold this for gems. */
#ifndef INOTIA_GAME_CHAR_SKILLRESET_H
#define INOTIA_GAME_CHAR_SKILLRESET_H

#include <stdint.h>

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SKILLRESET_POINT_PRICE 50 /* copper for each point that comes back */

int     SKILLRESET_GetPoints(CHAR *pChar); /* what is spent; the first level of the first skill was free */
int64_t SKILLRESET_GetPrice(CHAR *pChar);
void    SKILLRESET_Do(CHAR *pChar); /* the hero, whose shortcuts are those of the bar now; takes no money */

#ifdef __cplusplus
}
#endif
#endif
