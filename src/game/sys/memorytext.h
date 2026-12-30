/* MEMORYTEXT: the text tables. Three are loaded: the current language, the
 * language-independent one (_E: file names and the like) and the default (_Def). */
#ifndef INOTIA_GAME_SYS_MEMORYTEXT_H
#define INOTIA_GAME_SYS_MEMORYTEXT_H

#ifdef __cplusplus
extern "C" {
#endif

void MEMORYTEXT_Create(const char *szFile);
void MEMORYTEXT_Destroy(void);
const char *MEMORYTEXT_GetText(int nTextID); /* NULL when out of range */
/* PORT: texts of ours, behind all of the files. For the quest in extraquest.h and the seller in
 * materialseller.h; English in every language. */
enum {
    MEMORYTEXT_LIGHT_NAME = 60000,
    MEMORYTEXT_LIGHT_TASK,
    MEMORYTEXT_LIGHT_OFFER,
    MEMORYTEXT_LIGHT_DONE,
    MEMORYTEXT_MATERIAL_NAME,
    MEMORYTEXT_MATERIAL_SHOP,
    MEMORYTEXT_MATERIAL_TALK,
    MEMORYTEXT_TELEPORT_NAME, /* teleport.h */
    MEMORYTEXT_TELEPORT_DESC,
    MEMORYTEXT_WHIST_SPEED, /* a line of its description, before the value */
    MEMORYTEXT_EXTRA_END
};
/* PORT: puts the name from HERONAME_Get into the texts. What GetText gave out before stays
 * valid until the name changes once more, with bKeep until it has changed eight times. */
void MEMORYTEXT_ApplyHeroName(int bKeep);
void MEMORYTEXT_Create_E(const char *szFile);
void MEMORYTEXT_Destroy_E(void);
const char *MEMORYTEXT_GetText_E(int nTextID);
void MEMORYTEXT_Create_Def(const char *szFile);
void MEMORYTEXT_Destroy_Def(void);
const char *MEMORYTEXT_GetText_Def(int nTextID);

#ifdef __cplusplus
}
#endif
#endif
