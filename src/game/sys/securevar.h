/* SV: shadow copies of the values a memory editor would go for. The setters
 * store a copy in the CS secure variable store, the getters say whether the
 * value still matches it. */
#ifndef INOTIA_GAME_SYS_SECUREVAR_H
#define INOTIA_GAME_SYS_SECUREVAR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void SecureVariableInit(void);
void SecureVariableDestroy(void);
void SV_IDInfoInit(void); /* forget the main character */

void SV_GoldSet(int64_t nGold);
int  SV_GoldGet(int64_t nGold); /* 1 = matches, or nothing stored yet */
void SV_TStatPointSet(int nPoint);
int  SV_TStatPointGet(int nPoint);
void SV_InfoStatPointSet(int nPoint);
int  SV_InfoStatPointGet(int nPoint);
void SV_TSkillPointSet(int nPoint);
int  SV_TSkillPointGet(int nPoint);
/* pCharacter: a CHAR; ignored unless it is PLAYER_pMainPlayer */
void SV_MainCharacterSet(const void *pCharacter);
int  SV_MainCharacterGet(const void *pCharacter);

#ifdef __cplusplus
}
#endif
#endif
