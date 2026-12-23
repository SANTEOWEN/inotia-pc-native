/* char_fallback.c - stand-ins for the functions of src/game/char that are not
 * decompiled yet and for foreign symbols whose owners are not in the tree.
 * Each one is dropped by CMake when a real definition appears. */
#include "game/char/act.h"
#include "game/char/char.h"
#include "game/char/char_extern.h"
#include "game/char/charsystem.h"
#include "game/char/mercenary.h"
#include "game/char/monsterai.h"
#include "game/char/player.h"
#include "game/todo.h"

#ifndef INOTIA_HAVE_SCROLLTEXT_Target
SCROLLTEXT SCROLLTEXT_Target;
#endif

#ifndef INOTIA_HAVE_MONSYSTEM_GetMoney
/* 0x001d027c size 160 */
int MONSYSTEM_GetMoney(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("MONSYSTEM_GetMoney");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_GENSYSTEM_Reset
/* 0x001b3738 size 220 */
void GENSYSTEM_Reset(int nType, void *pObject)
{
    (void)nType; (void)pObject;
    INOTIA_TODO("GENSYSTEM_Reset");
}
#endif

#ifndef INOTIA_HAVE_INSTANTMSGSYSTEM_Add
/* 0x001f21ac size 344 */
int INSTANTMSGSYSTEM_Add(int nType, const char *szText, int x, int y, int nParam5, int nParam6,
    int nParam7, void *pChar)
{
    (void)nType; (void)szText; (void)x; (void)y; (void)nParam5; (void)nParam6; (void)nParam7;
    (void)pChar;
    INOTIA_TODO("INSTANTMSGSYSTEM_Add");
    return 0;
}
#endif

#ifndef INOTIA_HAVE_UIPlay_NextMap
/* 0x00170af0 size 72 */
void UIPlay_NextMap(void)
{
    INOTIA_TODO("UIPlay_NextMap");
}
#endif

#ifndef INOTIA_HAVE_UIPlay_CallInAppShopProc
/* 0x0016ff70 size 180 */
void UIPlay_CallInAppShopProc(void)
{
    INOTIA_TODO("UIPlay_CallInAppShopProc");
}
#endif

#ifndef INOTIA_HAVE_SCROLLTEXT_SetTarget
/* 0x001f3008 size 172 */
void SCROLLTEXT_SetTarget(CHAR *pTarget)
{
    (void)pTarget;
    INOTIA_TODO("SCROLLTEXT_SetTarget");
}
#endif

#ifndef INOTIA_HAVE_AchievementOnKillEnemy
/* 0x0013a63c size 1588 */
void AchievementOnKillEnemy(CHAR *pChar)
{
    (void)pChar;
    INOTIA_TODO("AchievementOnKillEnemy");
}
#endif
