/* The game language. GMAELOADER_Language* (gameloader.c) loads its texts. */
#include "game/sys/language.h"

#include <stddef.h>
#include <string.h>

#include "platform/cs/cs.h"
#include "platform/cs/jni.h"

static int ___LangConfig = -1; /* 0x2d43c8: < 0 = not asked yet */
static int s_nLanguage;        /* 0x2eb578 */

/* 0x12c370 size 400 */
int Extend_GetConfigLanguage(void)
{
    static const struct {
        const char *szCode;
        int nLanguage;
    } aCode[] = {
        { "KR", LANGUAGE_KOREAN },
        { "ko", LANGUAGE_KOREAN },
        { "JP", LANGUAGE_JAPANESE },
        { "ja", LANGUAGE_JAPANESE },
        { "zh-Hant", LANGUAGE_CHINESE_TRADITIONAL },
        { "TW", LANGUAGE_CHINESE_TRADITIONAL },
        { "zh-Hans", LANGUAGE_CHINESE_SIMPLIFIED },
        { "CN", LANGUAGE_CHINESE_SIMPLIFIED },
        { "fr", LANGUAGE_FRENCH },
        { "de", LANGUAGE_GERMAN }
    };
    char szCode[16] = { 0 };
    size_t i;

    if (___LangConfig >= 0)
        return ___LangConfig;

    CS_hlpGetLanguageCodeEx(0, szCode, sizeof szCode);
    ___LangConfig = LANGUAGE_ENGLISH;
    for (i = 0; i < sizeof aCode / sizeof aCode[0]; i++) {
        if (strcmp(szCode, aCode[i].szCode) == 0) {
            ___LangConfig = aCode[i].nLanguage;
            break;
        }
    }
    return ___LangConfig;
}

/* 0x1b2f28 size 12 */
int GetConfigLanguage(void)
{
    return s_nLanguage;
}

/* 0x1b2f34 size 24 */
void SetConfigLanguage(unsigned nLanguage)
{
    if (nLanguage < LANGUAGE_COUNT)
        s_nLanguage = (int)nLanguage;
}

/* 0x12c674 size 112 */
const char *GetCharStringFromPlist(const char *szFile, const char *szKey, unsigned nLanguage)
{
    int nIndex = nLanguage < LANGUAGE_COUNT ? (int)nLanguage : LANGUAGE_ENGLISH;
    const char *szText = jGetStringFromXmlEx(szFile, szKey, nIndex);

    if (nIndex != LANGUAGE_ENGLISH && (szText == NULL || *szText == '\0'))
        return jGetStringFromXmlEx(szFile, szKey, LANGUAGE_ENGLISH);
    return szText;
}
