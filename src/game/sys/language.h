/* The game language: 0 English, 1 Korean, 2 Simplified Chinese,
 * 3 Traditional Chinese, 4 Japanese, 5 French, 6 German. */
#ifndef INOTIA_GAME_SYS_LANGUAGE_H
#define INOTIA_GAME_SYS_LANGUAGE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Names invented; the numbers are what APPINFO_SetLang stores. */
enum {
    LANGUAGE_ENGLISH = 0,
    LANGUAGE_KOREAN = 1,
    LANGUAGE_CHINESE_SIMPLIFIED = 2,
    LANGUAGE_CHINESE_TRADITIONAL = 3,
    LANGUAGE_JAPANESE = 4,
    LANGUAGE_FRENCH = 5,
    LANGUAGE_GERMAN = 6,
    LANGUAGE_COUNT = 7,
    LANGUAGE_UNSET = 100 /* APPINFO_GetLang before the first start */
};

int  Extend_GetConfigLanguage(void); /* the device language */
int  GetConfigLanguage(void);        /* the game language */
void SetConfigLanguage(unsigned nLanguage);

/* A text of a string resource file ("config", "hive"), in English when the
 * language has none. May be NULL. */
const char *GetCharStringFromPlist(const char *szFile, const char *szKey, unsigned nLanguage);

#ifdef __cplusplus
}
#endif
#endif
