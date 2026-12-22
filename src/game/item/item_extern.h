/* item_extern.h - what src/game/item uses from modules that have no header yet.
 * item_fallback.c holds a stand-in for each; CMake drops it as soon as another
 * source file defines the symbol. */
#ifndef INOTIA_GAME_ITEM_EXTERN_H
#define INOTIA_GAME_ITEM_EXTERN_H

#include <stdint.h>

#include "game/char/char.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- characters (lane H) ---------------------------------------------------- */
extern CHAR *PLAYER_pMainPlayer;
extern CHAR *PLAYER_pActivePlayer;
extern CHAR *PLAYER_pNearNPC;
CHAR *CHARSYSTEM_Produce(int nType, int nID);
void  CHAR_SetSituation(CHAR *pChar, int nState);
int   CHAR_GetStat(CHAR *pChar, int nStat);
int   CHAR_GetFaceOffset(CHAR *pChar, int *pnX, int *pnY);
/* A free place around pChar, nMin to nMax pixels away; 0 when there is none */
int   CHAR_FindCharacterLocation(CHAR *pChar, CHAR *pOther, int nDirection, int nMin, int nMax,
                                 int *pnX, int *pnY);
void  PLAYER_UpdateShortcut(int nItemID);

/* ---- other systems ----------------------------------------------------------- */
void QUESTSYSTEM_OnEvent(int nEvent, int nID, int nCount); /* 0 = got an item */
int  NPCSYSTEM_GetFuncID(int nNPCID); /* NPCFUNCBASE row, negative none */
int  MERCENARYGROUPSKILLSYSTEM_CheckCondition(int nSkill, int nParam);
void MAP_SetShake(int nType);
void VIBRATION_Play(int nStrength);
struct ACTTRANS;
int  CHAR_ProcessActionDirectByActTrans(struct ACTTRANS *pTrans);
void CHARBOSS_AddEffectHolyBless(struct ACTTRANS *pTrans); /* does nothing */
int  INSTANTEFFECT_IsEmpty(void);
int  INSTANTEFFECT_ProcessAndDraw(void);
void INSTANTEFFECT_Destroy(void);
void UnlockAchievement(const char *szID);
void MONEY_DrawPorting(int64_t nMoney, int x, int y, int nAlign, int nFont, int bUnit, int nParam,
                       int nColor);
extern uint8_t t_inappitemcheck; /* the tutorial's item is on the screen */

#ifdef __cplusplus
}
#endif
#endif
