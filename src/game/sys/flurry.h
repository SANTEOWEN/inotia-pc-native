/* Flurry: usage statistics. Every function is empty in this release. Only
 * their addresses are known, not the arguments their callers pass. */
#ifndef INOTIA_GAME_SYS_FLURRY_H
#define INOTIA_GAME_SYS_FLURRY_H

#ifdef __cplusplus
extern "C" {
#endif

void Flurry_Start(void);
void Flurry_End(void);
void Flurry_EventCharacterLevel(void);
void Flurry_EventWipeOut(void);
void Flurry_EventCharacterClass(void);
void Flurry_EventMainCharacterLevel(void);
void Flurry_EventWipeOutMap(void);
void Flurry_EventPlayInfiniteDungeonQuest(void);
void Flurry_EventCompleteInfiniteDungeon(void);
void Flurry_EventItemMix(void);
void Flurry_EventItemEnchant(void);
void Flurry_EventBuyInAppPurchaseLevel(void);
void Flurry_EventSpendGemLevel(void);
void Flurry_EventTouchNoAdsLevel(void);
void Extend_FlurryStart(void);

#ifdef __cplusplus
}
#endif
#endif
