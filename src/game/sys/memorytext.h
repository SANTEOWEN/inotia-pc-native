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
/* PORT: puts the name from HERONAME_Get into the texts. What GetText gave out before stays
 * valid until the name changes once more. */
void MEMORYTEXT_ApplyHeroName(void);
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
