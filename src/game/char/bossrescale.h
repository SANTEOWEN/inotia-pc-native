/* bossrescale.h - PORT: stronger bosses for heroes above level 105. Nothing here is in the
 * original. */
#ifndef INOTIA_GAME_CHAR_BOSSRESCALE_H
#define INOTIA_GAME_CHAR_BOSSRESCALE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The bosses of these levels in the table are moved up, to 70..120 */
#define BOSSRESCALE_FIRST 59
#define BOSSRESCALE_LAST  97

/* Changes the bosses of the loaded MONDATABASE in memory; EXCELDATA_Create calls it once
 * for every table that it reads. The file stays as it is. */
void BOSSRESCALE_Apply(void);

int      BOSSRESCALE_GetLevel(int nLevel); /* the new level; others come back as they are */
uint32_t BOSSRESCALE_GetLife(int nLevel, uint32_t nLife);     /* nLevel: that of the table */
uint32_t BOSSRESCALE_GetDamage(int nLevel, uint32_t nDamage);

#ifdef __cplusplus
}
#endif
#endif
