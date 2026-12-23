/* monsterai.h - MONSTERAI: which of its skills a monster uses in combat. */
#ifndef INOTIA_GAME_CHAR_MONSTERAI_H
#define INOTIA_GAME_CHAR_MONSTERAI_H

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Not used, see the .c file (type name invented) */
#define MONSTERAI_PROC_COUNT 15
typedef int (*MONSTERAI_PROC)(CHAR *pChar);
extern MONSTERAI_PROC MONSTERAI_pfpFuncList[MONSTERAI_PROC_COUNT];

int MONSTERAI_Init(CHAR *pChar); /* 1: it has skills */
int MONSTERAI_RunAIProc(CHAR *pChar, CHARAI *pAI, ACT **ppAct); /* 1: *ppAct is what to do */
int MONSTERAI_CheckConditionProgress(CHAR *pChar, int nAIType); /* MONAIINFOBASE row */
int MONSTERAI_IsConditionProgress(int nAIType);
int MONSTERAI_CheckConditionTarget(void);
int MONSTERAI_IsActive(const CHAR *pChar);
int MONSTERAI_IsConditionTarget(int nAIType);

#ifdef __cplusplus
}
#endif
#endif
