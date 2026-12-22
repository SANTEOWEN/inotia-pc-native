/* item_fallback.c - stand-ins for the foreign symbols of item_extern.h until
 * their owners land. NOT decompiled code; see cmake/inotia_fallback.cmake. */
#include "game/item/item_extern.h"

#include <stddef.h>

#include "game/todo.h"

#ifndef INOTIA_HAVE_PLAYER_pMainPlayer
CHAR *PLAYER_pMainPlayer;
#endif

#ifndef INOTIA_HAVE_PLAYER_pActivePlayer
CHAR *PLAYER_pActivePlayer;
#endif

#ifndef INOTIA_HAVE_PLAYER_pNearNPC
CHAR *PLAYER_pNearNPC;
#endif

#ifndef INOTIA_HAVE_CHARSYSTEM_Produce
/* 0x1a5250 size 1760 */
CHAR *CHARSYSTEM_Produce(int nType, int nID)
{
    (void)nType;
    (void)nID;
    INOTIA_TODO("CHARSYSTEM_Produce");
    return NULL;
}
#endif

#ifndef INOTIA_HAVE_CHAR_SetSituation
/* 0x185704 size 80 */
void CHAR_SetSituation(CHAR *pChar, int nState)
{
    (void)pChar;
    (void)nState;
    INOTIA_TODO("CHAR_SetSituation");
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetStat
/* 0x186574 size 60 */
int CHAR_GetStat(CHAR *pChar, int nStat)
{
    (void)pChar;
    (void)nStat;
    INOTIA_TODO("CHAR_GetStat");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_GetFaceOffset
/* 0x18b80c size 272 */
int CHAR_GetFaceOffset(CHAR *pChar, int *pnX, int *pnY)
{
    (void)pChar;
    *pnX = 0;
    *pnY = 0;
    INOTIA_TODO("CHAR_GetFaceOffset");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_CHAR_FindCharacterLocation
/* 0x197240 size 732 */
int CHAR_FindCharacterLocation(CHAR *pChar, CHAR *pOther, int nDirection, int nMin, int nMax,
                               int *pnX, int *pnY)
{
    (void)pChar;
    (void)pOther;
    (void)nDirection;
    (void)nMin;
    (void)nMax;
    (void)pnX;
    (void)pnY;
    INOTIA_TODO("CHAR_FindCharacterLocation");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_PLAYER_UpdateShortcut
/* 0x1d620c size 112 */
void PLAYER_UpdateShortcut(int nItemID)
{
    (void)nItemID;
    INOTIA_TODO("PLAYER_UpdateShortcut");
}
#endif

#ifndef INOTIA_HAVE_QUESTSYSTEM_OnEvent
/* 0x1d8b20 size 2112 */
void QUESTSYSTEM_OnEvent(int nEvent, int nID, int nCount)
{
    (void)nEvent;
    (void)nID;
    (void)nCount;
    INOTIA_TODO("QUESTSYSTEM_OnEvent");
}
#endif

#ifndef INOTIA_HAVE_NPCSYSTEM_GetFuncID
/* 0x1d37fc size 160 */
int NPCSYSTEM_GetFuncID(int nNPCID)
{
    (void)nNPCID;
    INOTIA_TODO("NPCSYSTEM_GetFuncID");
    return -1;
}
#endif

#ifndef INOTIA_HAVE_MERCENARYGROUPSKILLSYSTEM_CheckCondition
/* 0x1cb4c8 size 144 */
int MERCENARYGROUPSKILLSYSTEM_CheckCondition(int nSkill, int nParam)
{
    (void)nSkill;
    (void)nParam;
    INOTIA_TODO("MERCENARYGROUPSKILLSYSTEM_CheckCondition");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_MAP_SetShake
/* 0x1c5b90 size 100 */
void MAP_SetShake(int nType)
{
    (void)nType;
    INOTIA_TODO("MAP_SetShake");
}
#endif

#ifndef INOTIA_HAVE_VIBRATION_Play
/* 0x1edbc8 size 80 */
void VIBRATION_Play(int nStrength)
{
    (void)nStrength;
    INOTIA_TODO("VIBRATION_Play");
}
#endif

#ifndef INOTIA_HAVE_CHARBOSS_AddEffectHolyBless
/* 0x1a46c8 size 4: empty in the original */
void CHARBOSS_AddEffectHolyBless(struct ACTTRANS *pTrans)
{
    (void)pTrans;
}
#endif

#ifndef INOTIA_HAVE_CHAR_ProcessActionDirectByActTrans
/* 0x19a444 size 1680 */
int CHAR_ProcessActionDirectByActTrans(struct ACTTRANS *pTrans)
{
    (void)pTrans;
    INOTIA_TODO("CHAR_ProcessActionDirectByActTrans");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_INSTANTEFFECT_IsEmpty
/* 0x1b4b94 size 24: true while nothing can add one */
int INSTANTEFFECT_IsEmpty(void)
{
    return 1;
}
#endif

#ifndef INOTIA_HAVE_INSTANTEFFECT_ProcessAndDraw
/* 0x1b4bac size 244 */
int INSTANTEFFECT_ProcessAndDraw(void)
{
    INOTIA_TODO("INSTANTEFFECT_ProcessAndDraw");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_INSTANTEFFECT_Destroy
/* 0x1b53e4 size 84: no pool yet */
void INSTANTEFFECT_Destroy(void)
{
}
#endif

#ifndef INOTIA_HAVE_UnlockAchievement
void UnlockAchievement(const char *szID)
{
    (void)szID;
    INOTIA_TODO("UnlockAchievement");
}
#endif

#ifndef INOTIA_HAVE_MONEY_DrawPorting
/* 0x1cfcd4 size 616 */
void MONEY_DrawPorting(int64_t nMoney, int x, int y, int nAlign, int nFont, int bUnit, int nParam,
                       int nColor)
{
    (void)nMoney;
    (void)x;
    (void)y;
    (void)nAlign;
    (void)nFont;
    (void)bUnit;
    (void)nParam;
    (void)nColor;
    INOTIA_TODO("MONEY_DrawPorting");
}
#endif

#ifndef INOTIA_HAVE_t_inappitemcheck
uint8_t t_inappitemcheck;
#endif
